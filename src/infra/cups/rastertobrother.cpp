// CUPS filter rastertobrother — converte PWG raster CUPS em stream Brother
// HL-L1222 (PJL + PCL Mode 1030 / Mode9 block format) na stdout.
//
// Pipeline CUPS: ... → pdftoraster → CUPS PWG raster (stdin) →
//   rastertobrother → /dev/usb/lp0 (backend USB).
//
// Argv (CUPS):
//   argv[1] job-id, argv[2] user, argv[3] title, argv[4] copies,
//   argv[5] options, argv[6] (opcional) input file.
//
// Para cada page: lê header PWG, instancia BrotherBlockEncoder com
// line_bytes = cupsBytesPerLine, processa raster linha-a-linha,
// emite begin_stream/process_chunk/end_stream do encoder.
//
// Multi-page: cada nova página reinicia o encoder mas o PJL header é
// emitido só uma vez. (Para a HL-L1222 simples, multi-page = N jobs PCL
// com form feeds; manter um único job PJL agrupando todas.)

#include "domain/entities/JobConfig.hpp"
#include "infra/cups/MemoryFullDetector.hpp"
#include "infra/encoders/BrotherBlockEncoder.hpp"
#include "infra/encoders/PageDownscaler.hpp"
#include "infra/encoders/RasterDownscale.hpp"

#include <cups/raster.h>
#include <cups/sidechannel.h>
#include <fcntl.h>

#include <sys/types.h>  // ssize_t

#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

void write_all(const std::vector<std::uint8_t>& bytes) {
    if (bytes.empty()) return;
    (void)std::fwrite(bytes.data(), 1, bytes.size(), stdout);
}

// MEM.3.2 — após enviar o stream, faz poll do back-channel via
// cupsBackChannelRead (o backend `usb` repassa o EP 0x82 IN da impressora)
// procurando CODE=30016 (MEMORY FULL). Retorna true se detectou.
//
// Por que cupsBackChannelRead e NÃO libusb: durante o job o backend detém
// o claim exclusivo do device; um claim_interface libusb concorrente
// falharia (LIBUSB_ERROR_BUSY). cupsBackChannelRead é a API CUPS para o
// filtro ler o que o backend recebeu — sem contenção.
//
// O back-channel é assíncrono/laggy: pollamos até `budget` segundos com
// reads curtos. Desabilitável via BR_MEMFULL_POLL_SECS=0 (ex.: backends
// sem bidi). Default conservador (3s) pra não atrasar jobs OK.
bool poll_memory_full(double budget_secs) {
    if (budget_secs <= 0.0) return false;

    std::fflush(stdout);  // garante que o stream chegou ao backend.

    MemoryFullDetector det;
    const auto deadline = std::chrono::steady_clock::now()
                          + std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::duration<double>(budget_secs));

    std::array<char, 512> buf{};
    while (std::chrono::steady_clock::now() < deadline) {
        // Read curto (0.5s); cupsBackChannelRead retorna >0 com bytes,
        // 0 em timeout, <0 em erro/sem-bidi. Em erro, paramos (não há
        // back-channel a ler).
        const ssize_t n = cupsBackChannelRead(buf.data(), buf.size(), 0.5);
        if (n > 0) {
            if (det.feed(std::string_view(buf.data(),
                                          static_cast<std::size_t>(n)))) {
                return true;  // detectou agora.
            }
        } else if (n < 0) {
            break;  // backend sem bidi ou erro: nada a fazer.
        }
        // n == 0: timeout do read, segue tentando até o deadline global.
    }
    return det.memory_full();
}

// Mapeia nomes PPD/CUPS -> nomes PJL Brother.
std::string map_paper(const std::string& v) {
    if (v == "A4") return "A4";
    if (v == "Letter") return "LETTER";
    if (v == "Legal") return "LEGAL";
    if (v == "Executive") return "EXECUTIVE";
    if (v == "FanFoldGermanLegal" || v == "Folio") return "FOLIO";
    if (v == "A5") return "A5";
    if (v == "ISOB5") return "B5";
    if (v == "B5") return "JISB5";
    return v;  // pass-through (CUSTOM*, etc.)
}

std::string map_media(const std::string& v) {
    if (v == "PLAIN") return "REGULAR";
    if (v == "RECYCLED") return "RECYCLED";
    if (v == "THIN") return "THIN";
    if (v == "THICK") return "THICK";
    if (v == "THICKER") return "THICK2";
    return v;
}

// Gera timestamp humano-legível "Wed,06 May 2026 09:15:32" e
// jobtime ISO-compacto "20260506091532" do clock atual.
std::pair<std::string, std::string> current_timestamps() {
    const auto now = std::chrono::system_clock::now();
    const auto t = std::chrono::system_clock::to_time_t(now);
    std::tm gm{};
    gmtime_r(&t, &gm);

    std::ostringstream human;
    static const char* days[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    static const char* months[] = {"Jan","Feb","Mar","Apr","May","Jun",
                                    "Jul","Aug","Sep","Oct","Nov","Dec"};
    human << days[gm.tm_wday] << ","
          << std::setw(2) << std::setfill('0') << gm.tm_mday << " "
          << months[gm.tm_mon] << " "
          << (gm.tm_year + 1900) << " "
          << std::setw(2) << std::setfill('0') << gm.tm_hour << ":"
          << std::setw(2) << std::setfill('0') << gm.tm_min << ":"
          << std::setw(2) << std::setfill('0') << gm.tm_sec;

    std::ostringstream iso;
    iso << (gm.tm_year + 1900)
        << std::setw(2) << std::setfill('0') << (gm.tm_mon + 1)
        << std::setw(2) << std::setfill('0') << gm.tm_mday
        << std::setw(2) << std::setfill('0') << gm.tm_hour
        << std::setw(2) << std::setfill('0') << gm.tm_min
        << std::setw(2) << std::setfill('0') << gm.tm_sec;
    return {human.str(), iso.str()};
}

// Parsa string de opções CUPS no formato "key=value key2=value2 booleankey".
JobConfig parse_options(const std::string& opts, const std::string& job_name,
                        const std::string& user) {
    JobConfig cfg;
    cfg.job_name = job_name.empty() ? "DRV_JOB" : job_name;
    auto [human_ts, iso_ts] = current_timestamps();
    cfg.printlog_timestamp = human_ts;
    cfg.jobtime = iso_ts;
    if (const char* host = std::getenv("HOSTNAME"); host && *host) {
        cfg.nodename = host;
    }
    if (!user.empty()) cfg.login_user = user;
    cfg.driver_id = "brhll1222d-1.0";

    std::istringstream iss(opts);
    std::string token;
    while (iss >> token) {
        const auto eq = token.find('=');
        const std::string key = (eq == std::string::npos) ? token : token.substr(0, eq);
        const std::string val = (eq == std::string::npos) ? "" : token.substr(eq + 1);

        if (key == "PageSize" || key == "media") {
            cfg.paper = map_paper(val);
        } else if (key == "MediaType") {
            cfg.media_type = map_media(val);
        } else if (key == "MediaWeight") {
            // Buckets PPD: G65_75, G75_90, G90_105, G105_163.
            // Toma valor médio do range, papel pesado triggera HALF feed.
            if (val == "G65_75") cfg.media_weight = 70;
            else if (val == "G75_90") cfg.media_weight = 82;
            else if (val == "G90_105") cfg.media_weight = 97;
            else if (val == "G105_163") { cfg.media_weight = 134; cfg.paper_feed_speed = "HALF"; }
        } else if (key == "InputSlot") {
            cfg.source_tray = val;
        } else if (key == "Resolution") {
            // "600dpi" -> 600
            try {
                cfg.resolution = static_cast<std::uint16_t>(std::stoul(val));
            } catch (...) {
                // ignora resolução inválida
            }
        } else if (key == "TonerSaveMode") {
            cfg.economode = (val == "True" || val == "1" || val == "ON");
        } else if (key == "copies" || key == "Copies") {
            try {
                cfg.copies = static_cast<std::uint16_t>(std::stoul(val));
            } catch (...) {
                // ignora cópias inválidas
            }
        }
    }
    return cfg;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 6 || argc > 7) {
        std::fprintf(stderr,
                     "Usage: %s job-id user title copies options [file]\n",
                     argv[0]);
        return 1;
    }

    int fd = 0;
    if (argc == 7) {
        fd = ::open(argv[6], O_RDONLY);
        if (fd < 0) {
            std::fprintf(stderr,
                         "ERROR: rastertobrother: open(%s) failed\n", argv[6]);
            return 1;
        }
    }

    cups_raster_t* ras = cupsRasterOpen(fd, CUPS_RASTER_READ);
    if (!ras) {
        std::fprintf(stderr,
                     "ERROR: rastertobrother: cupsRasterOpen failed\n");
        return 1;
    }

    const std::string job_name = argc > 3 ? argv[3] : "DRV_JOB";
    const std::string user = argc > 2 ? argv[2] : "";
    const std::string opts = argc > 5 ? argv[5] : "";

    JobConfig cfg = parse_options(opts, job_name, user);

    // E10.1.3: page-by-page checkpoint. Quando atingido `pages_per_job`,
    // emite EOJ + UEL + reabre novo PJL JOB para liberar memória da
    // impressora em jobs longos. Default 0 = unlimited.
    std::size_t pages_per_job = 0;
    if (const char* env = std::getenv("BR_PAGES_PER_JOB"); env != nullptr) {
        try {
            pages_per_job = std::stoul(env);
        } catch (...) {
            pages_per_job = 0;
        }
    }

    // MEM.3.1 — downscale adaptativo 600 -> 300 dpi. Limiar configuravel via
    // env (calibravel sem recompilar; rede de seguranca MEM.3.2 cobre erro
    // de calibracao para mais). BR_DOWNSCALE=off desliga o adaptativo
    // (two-way door do ADR-001): mantem o caminho 600 dpi byte-exato.
    std::size_t downscale_limit = LIMIAR_DOWNSCALE_BYTES;
    if (const char* env = std::getenv("BR_DOWNSCALE_LIMIT_BYTES"); env != nullptr) {
        try { downscale_limit = std::stoul(env); } catch (...) {}
    }
    bool downscale_enabled = true;
    if (const char* env = std::getenv("BR_DOWNSCALE"); env != nullptr) {
        const std::string v(env);
        downscale_enabled = !(v == "off" || v == "0" || v == "OFF");
    }
    const PageDownscaler downscaler(downscale_limit);

    // Resolucao por-JOB unica (decisao travada no ADR-001 / tarefa MEM.3.1):
    // a PRIMEIRA pagina decide a resolucao do job inteiro (evita header PJL
    // misto). Paginas seguintes herdam a mesma resolucao: se o job e 300,
    // todas decimam; se e 600, nenhuma decima. A pagina densa que ainda assim
    // estoure e capturada pela rede de seguranca MEM.3.2 (poll depois).
    std::unique_ptr<BrotherBlockEncoder> encoder;
    bool job_resolution_decidida = false;
    std::uint16_t job_resolucao = 600;
    cups_page_header2_t header;
    int page = 0;

    while (cupsRasterReadHeader2(ras, &header)) {
        if (header.cupsBitsPerPixel != 1
            || header.cupsBitsPerColor != 1
            || header.cupsNumColors != 1) {
            std::fprintf(stderr,
                         "ERROR: rastertobrother: unsupported raster (bpp=%u "
                         "bpc=%u nc=%u). HL-L1222 requires 1bpp mono.\n",
                         header.cupsBitsPerPixel, header.cupsBitsPerColor,
                         header.cupsNumColors);
            cupsRasterClose(ras);
            return 1;
        }

        const std::size_t src_line_bytes = header.cupsBytesPerLine;
        const std::size_t src_width = header.cupsWidth;
        const std::size_t src_lines = header.cupsHeight;

        ++page;
        std::fprintf(stderr,
                     "INFO: rastertobrother: page %d  %ux%u  bpl=%zu  lines=%zu\n",
                     page, header.cupsWidth, header.cupsHeight,
                     src_line_bytes, src_lines);

        // MEM.3.1 — bufferiza a pagina inteira (custo de host trivial, ~4 MB)
        // ANTES de encodar, para estimar footprint e decidir 600 vs 300.
        std::vector<std::uint8_t> page_buf(src_lines * src_line_bytes, 0);
        for (std::size_t i = 0; i < src_lines; ++i) {
            const auto read = cupsRasterReadPixels(
                ras, page_buf.data() + i * src_line_bytes,
                static_cast<unsigned>(src_line_bytes));
            if (read != src_line_bytes) {
                std::fprintf(stderr,
                             "ERROR: rastertobrother: short read line %zu\n", i);
                cupsRasterClose(ras);
                return 1;
            }
        }

        // Resolucao do job e config base (decididas na primeira pagina).
        if (!job_resolution_decidida) {
            // Header NumCopies override se config nao tem.
            if (!cfg.copies && header.NumCopies > 0) {
                cfg.copies = static_cast<std::uint16_t>(header.NumCopies);
            }
            // Resolucao base do header se nao veio em opts (entrada do filtro
            // e sempre 600 dpi no pipeline; o downscale pode rebaixar).
            if (!cfg.resolution && header.HWResolution[0] > 0) {
                cfg.resolution =
                    static_cast<std::uint16_t>(header.HWResolution[0]);
            }
        }

        // Decide a resolucao desta pagina via estimativa de footprint.
        // O resultado contem o raster FINAL (intacto a 600; decimado a 300).
        DecisaoPagina dec;
        if (downscale_enabled) {
            dec = downscaler.decide(page_buf, src_width, src_lines,
                                    src_line_bytes, cfg, 128);
        } else {
            dec.decimou = false;
            dec.resolucao = cfg.resolution.value_or(600);
            dec.largura = src_width;
            dec.altura = src_lines;
            dec.bytes_por_linha = src_line_bytes;
            dec.raster = std::move(page_buf);
        }

        // Resolucao por-JOB: a primeira pagina fixa a resolucao do job.
        if (!job_resolution_decidida) {
            job_resolucao = dec.resolucao;
            cfg.resolution = job_resolucao;
            job_resolution_decidida = true;
        } else if (dec.resolucao != job_resolucao) {
            // Pagina seguinte divergiu da resolucao do job. Resolucao unica
            // por job (decisao travada): forca esta pagina para a resolucao
            // do job para manter o header PJL coerente.
            if (job_resolucao == 300 && !dec.decimou) {
                // Job e 300 mas esta pagina nao decimou: decima agora.
                auto d2 = raster_downscale::decima_2x2_or(
                    page_buf.empty() ? dec.raster : page_buf,
                    src_width, src_lines, src_line_bytes);
                dec.decimou = true;
                dec.resolucao = 300;
                dec.largura = d2.largura;
                dec.altura = d2.altura;
                dec.bytes_por_linha = d2.bytes_por_linha;
                dec.raster = std::move(d2.dados);
            } else if (job_resolucao == 600 && dec.decimou) {
                // Job e 600 mas esta pagina queria 300: mantem 600 (raster
                // original). A rede de seguranca MEM.3.2 cobre se estourar.
                std::fprintf(stderr,
                             "WARNING: rastertobrother: page %d densa em job "
                             "600 dpi; mantida 600 (resolucao unica por job)\n",
                             page);
                dec.decimou = false;
                dec.resolucao = 600;
                dec.largura = src_width;
                dec.altura = src_lines;
                dec.bytes_por_linha = src_line_bytes;
                dec.raster = std::move(page_buf);
            }
        }

        if (dec.decimou) {
            // UX hibrido (ADR-001): auto-fallback silencioso para o usuario,
            // mas com rastro no log do CUPS. Sem em-dash (regra do projeto).
            std::fprintf(stderr, "INFO: rastertobrother: %s\n",
                         MSG_FALLBACK_DOWNSCALE);
        }

        const std::size_t enc_line_bytes = dec.bytes_por_linha;

        if (!encoder) {
            encoder =
                std::make_unique<BrotherBlockEncoder>(enc_line_bytes, cfg, 128);
            write_all(encoder->begin_stream());
        } else if (pages_per_job > 0
                   && static_cast<std::size_t>(page - 1) % pages_per_job == 0) {
            // Checkpoint: fecha job atual e reabre antes desta pagina.
            std::fprintf(stderr,
                         "INFO: rastertobrother: checkpoint at page %d "
                         "(every %zu pages)\n", page, pages_per_job);
            write_all(encoder->end_stream());
            encoder =
                std::make_unique<BrotherBlockEncoder>(enc_line_bytes, cfg, 128);
            write_all(encoder->begin_stream());
        } else {
            // Boundary normal entre paginas dentro do mesmo PJL JOB:
            // form feed + reabrir compression para nova pagina.
            write_all(encoder->page_break());
        }

        // Alimenta o raster FINAL (intacto a 600; decimado a 300) ao encoder.
        std::vector<std::uint8_t> line(enc_line_bytes, 0);
        for (std::size_t i = 0; i < dec.altura; ++i) {
            const std::size_t off = i * enc_line_bytes;
            for (std::size_t b = 0; b < enc_line_bytes; ++b) {
                line[b] = (off + b < dec.raster.size()) ? dec.raster[off + b]
                                                        : 0;
            }
            write_all(encoder->process_chunk(line));
        }

        std::fprintf(stderr, "PAGE: %d 1\n", page);
    }

    if (encoder) {
        write_all(encoder->end_stream());
    } else {
        std::fprintf(stderr,
                     "ERROR: rastertobrother: no pages received\n");
        cupsRasterClose(ras);
        return 1;
    }

    cupsRasterClose(ras);
    std::fflush(stdout);

    // MEM.3.2 — erro honesto de MEMORY FULL. Sem isto, uma página densa
    // 600dpi que estoura 1 MB de RAM da impressora resulta em CUPS
    // reportando "Job completed" e nada sai (silent-discard). Pollamos o
    // back-channel; se a impressora reportou CODE=30016, falhamos o job
    // com mensagem clara que o CUPS captura no stderr.
    double memfull_budget = 3.0;  // segundos
    if (const char* env = std::getenv("BR_MEMFULL_POLL_SECS"); env != nullptr) {
        try {
            memfull_budget = std::stod(env);
        } catch (...) {
            memfull_budget = 3.0;
        }
    }
    if (poll_memory_full(memfull_budget)) {
        std::fprintf(stderr, "ERROR: %s\n",
                     MemoryFullDetector::error_message().c_str());
        return 1;
    }

    return 0;
}
