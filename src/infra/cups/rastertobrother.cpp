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

    std::unique_ptr<BrotherBlockEncoder> encoder;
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

        const std::size_t line_bytes = header.cupsBytesPerLine;
        const std::size_t lines = header.cupsHeight;

        ++page;
        std::fprintf(stderr,
                     "INFO: rastertobrother: page %d  %ux%u  bpl=%zu  lines=%zu\n",
                     page, header.cupsWidth, header.cupsHeight, line_bytes, lines);

        if (!encoder) {
            // Header NumCopies override se config não tem.
            if (!cfg.copies && header.NumCopies > 0) {
                cfg.copies = static_cast<std::uint16_t>(header.NumCopies);
            }
            // Resolução do header se não veio em opts.
            if (!cfg.resolution && header.HWResolution[0] > 0) {
                cfg.resolution = static_cast<std::uint16_t>(header.HWResolution[0]);
            }
            encoder = std::make_unique<BrotherBlockEncoder>(line_bytes, cfg, 128);
            write_all(encoder->begin_stream());
        } else if (pages_per_job > 0
                   && static_cast<std::size_t>(page - 1) % pages_per_job == 0) {
            // Checkpoint: fecha job atual e reabre antes desta página.
            std::fprintf(stderr,
                         "INFO: rastertobrother: checkpoint at page %d "
                         "(every %zu pages)\n", page, pages_per_job);
            write_all(encoder->end_stream());
            encoder = std::make_unique<BrotherBlockEncoder>(line_bytes, cfg, 128);
            write_all(encoder->begin_stream());
        } else {
            // Boundary normal entre páginas dentro do mesmo PJL JOB:
            // form feed + reabrir compression para nova página.
            write_all(encoder->page_break());
        }

        std::vector<std::uint8_t> line(line_bytes, 0);
        for (std::size_t i = 0; i < lines; ++i) {
            const auto read = cupsRasterReadPixels(ras, line.data(),
                                                   static_cast<unsigned>(line_bytes));
            if (read != line_bytes) {
                std::fprintf(stderr,
                             "ERROR: rastertobrother: short read line %zu\n", i);
                cupsRasterClose(ras);
                return 1;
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
