#include "BrotherBlockEncoder.hpp"
#include "Mode9Codec.hpp"

#include <span>
#include <utility>

BrotherBlockEncoder::BrotherBlockEncoder(std::size_t line_bytes,
                                         std::string job_name,
                                         std::size_t lines_per_band)
    : line_bytes_(line_bytes),
      lines_per_band_(lines_per_band),
      seed_(line_bytes, 0) {
    config_.job_name = std::move(job_name);
}

BrotherBlockEncoder::BrotherBlockEncoder(std::size_t line_bytes,
                                         JobConfig config,
                                         std::size_t lines_per_band)
    : line_bytes_(line_bytes),
      config_(std::move(config)),
      lines_per_band_(lines_per_band),
      seed_(line_bytes, 0) {}

namespace {

void append_set_str(std::string& s, const char* key,
                    const std::optional<std::string>& v) {
    if (v && !v->empty()) {
        s += "@PJL SET ";
        s += key;
        s += " = ";
        s += *v;
        s += "\n";
    }
}

void append_set_uint(std::string& s, const char* key,
                     const std::optional<std::uint32_t>& v) {
    if (v) {
        s += "@PJL SET ";
        s += key;
        s += " = ";
        s += std::to_string(*v);
        s += "\n";
    }
}

void append_set_bool(std::string& s, const char* key,
                     const std::optional<bool>& v) {
    if (v) {
        s += "@PJL SET ";
        s += key;
        s += " = ";
        s += (*v ? "ON" : "OFF");
        s += "\n";
    }
}

}  // namespace

std::vector<std::uint8_t> BrotherBlockEncoder::begin_stream() {
    std::string s;
    s += "\x1B%-12345X";
    s += "@PJL\n";

    // Metadata @PJL SET LOGINUSER + PRINTLOG (ground-truth captura oficial)
    if (config_.login_user) {
        s += "@PJL SET LOGINUSER=\"" + *config_.login_user + "\"\n";
    }

    s += "@PJL JOB NAME=\"" + config_.job_name + "\"\n";

    s += "@PJL SET STRINGCODESET=";
    s += config_.string_code_set.value_or("UTF8");
    s += "\n";

    s += "@PJL SET RAS1200MODE = OFF\n";

    append_set_uint(s, "RESOLUTION",
                    config_.resolution.has_value()
                        ? std::optional<std::uint32_t>(*config_.resolution)
                        : std::optional<std::uint32_t>(600));

    append_set_uint(s, "COPY",
                    config_.copies.has_value()
                        ? std::optional<std::uint32_t>(*config_.copies)
                        : std::nullopt);

    append_set_bool(s, "ECONOMODE",
                    config_.economode.has_value()
                        ? config_.economode
                        : std::optional<bool>(false));

    append_set_str(s, "SOURCETRAY",
                   config_.source_tray.has_value()
                       ? config_.source_tray
                       : std::optional<std::string>("TRAY1"));

    append_set_str(s, "MEDIATYPE",
                   config_.media_type.has_value()
                       ? config_.media_type
                       : std::optional<std::string>("REGULAR"));

    append_set_str(s, "PAPER", config_.paper);

    append_set_str(s, "ORIENTATION",
                   config_.orientation.has_value()
                       ? config_.orientation
                       : std::optional<std::string>("PORTRAIT"));

    append_set_bool(s, "HQMMODE", config_.hqm_mode);
    append_set_str(s, "PAPERFEEDSPEED", config_.paper_feed_speed);

    append_set_uint(s, "RIGHTMARGIN",
                    config_.right_margin.has_value()
                        ? std::optional<std::uint32_t>(*config_.right_margin)
                        : std::nullopt);

    append_set_str(s, "PAGEPROTECT",
                   config_.page_protect.has_value()
                       ? config_.page_protect
                       : std::optional<std::string>("AUTO"));

    append_set_str(s, "OUTBIN", config_.out_bin);

    append_set_uint(s, "AUTOSLEEP", config_.auto_sleep);
    append_set_uint(s, "TIMEOUTSLEEP", config_.timeout_sleep);

    if (config_.driver_id) {
        s += "@PJL JOBSETTINGLOG DRIVER = \"" + *config_.driver_id + "\"\n";
    }

    // PRINTLOG metadata (E11.5).
    if (config_.printlog_timestamp || config_.login_user || config_.nodename) {
        s += "@PJL PRINTLOG ITEM = 1,PRINTER\n";
        if (config_.printlog_timestamp) {
            s += "@PJL PRINTLOG ITEM = 2," + *config_.printlog_timestamp + "\n";
        }
        if (config_.login_user) {
            s += "@PJL PRINTLOG ITEM = 3," + *config_.login_user + "\n";
        }
        if (config_.nodename) {
            s += "@PJL PRINTLOG ITEM = 4," + *config_.nodename + "\n";
        }
    }
    if (config_.jobtime) {
        s += "@PJL SET JOBTIME = " + *config_.jobtime + "\n";
    }

    s += "@PJL ENTER LANGUAGE = PCL\n";

    // PCL setup byte-exato matching captura oficial Brother
    s += "\x1B" "E";
    s += "\x1B&l26a6d1E";
    s += "\x1B&l1001H";
    // Unit of measure + raster resolution: resolucao-aware (MEM.3.1). O PJL
    // ja respeita config_.resolution; o PCL precisa ser COERENTE, senao PJL
    // diz 300 e PCL diz 600 = stream incoerente (firmware renderiza errado).
    // Default (sem config) = 600, bytes EXATOS preservando o golden.
    if (config_.resolution.has_value() && *config_.resolution == 300) {
        s += "\x1B&u300D";
        s += "\x1B*t300R";
    } else {
        s += "\x1B&u600D";
        s += "\x1B*t600R";
    }
    s += "\x1B&l1X";
    s += "\x1B&l0S";
    s += "\x1B*b1030m";
    return {s.begin(), s.end()};
}

std::vector<std::uint8_t>
BrotherBlockEncoder::process_chunk(const std::vector<std::uint8_t>& chunk) {
    chunk_buffer_.insert(chunk_buffer_.end(), chunk.begin(), chunk.end());
    return consume_complete_lines();
}

std::vector<std::uint8_t> BrotherBlockEncoder::consume_complete_lines() {
    std::vector<std::uint8_t> out;
    while (chunk_buffer_.size() >= line_bytes_) {
        std::vector<std::uint8_t> line(
            chunk_buffer_.begin(),
            chunk_buffer_.begin() + static_cast<std::ptrdiff_t>(line_bytes_));
        chunk_buffer_.erase(
            chunk_buffer_.begin(),
            chunk_buffer_.begin() + static_cast<std::ptrdiff_t>(line_bytes_));

        // Seed é a linha anterior (mantém continuidade através de boundaries
        // de band). Auditoria empírica confirma: printer L1222 não reseta
        // seed no início de novas bandas - quebrar continuidade gera
        // artefatos visuais na primeira linha de cada banda.
        band_.push_back(encode_one_line(line));
        seed_ = std::move(line);

        if (band_.size() >= lines_per_band_) {
            auto block = flush_band();
            out.insert(out.end(), block.begin(), block.end());
        }
    }
    return out;
}

std::vector<std::uint8_t> BrotherBlockEncoder::page_break() {
    std::vector<std::uint8_t> out;

    // Flush partial line zero-padded.
    if (!chunk_buffer_.empty()) {
        chunk_buffer_.resize(line_bytes_, 0);
        std::vector<std::uint8_t> line = chunk_buffer_;
        chunk_buffer_.clear();
        band_.push_back(encode_one_line(line));
        seed_ = std::move(line);
    }
    if (!band_.empty()) {
        auto block = flush_band();
        out.insert(out.end(), block.begin(), block.end());
    }

    // End raster + form feed (ejeta página) + reabre compression para
    // próxima página dentro do mesmo PJL JOB.
    std::string s;
    s += "1030M\x0C";
    s += "\x1B*b1030m";
    out.insert(out.end(), s.begin(), s.end());

    // Reset seed: próxima página começa do zero (não há continuidade
    // visual entre páginas separadas).
    std::fill(seed_.begin(), seed_.end(), 0);

    return out;
}

std::vector<std::uint8_t> BrotherBlockEncoder::end_stream() {
    std::vector<std::uint8_t> out;

    // Flush partial line: zero-pad
    if (!chunk_buffer_.empty()) {
        chunk_buffer_.resize(line_bytes_, 0);
        std::vector<std::uint8_t> line = chunk_buffer_;
        chunk_buffer_.clear();
        band_.push_back(encode_one_line(line));
        seed_ = std::move(line);
    }

    // Flush band parcial
    if (!band_.empty()) {
        auto block = flush_band();
        out.insert(out.end(), block.begin(), block.end());
    }

    // End raster + form feed + EOJ
    std::string tail;
    tail += "1030M\x0C";
    tail += "\x1B%-12345X";
    tail += "@PJL EOJ NAME=\"" + config_.job_name + "\"\n";
    tail += "\x1B%-12345X";
    out.insert(out.end(), tail.begin(), tail.end());
    return out;
}

std::vector<std::uint8_t>
BrotherBlockEncoder::encode_one_line(const std::vector<std::uint8_t>& source) {
    return Mode9Codec::encode_line(
        std::span<const std::uint8_t>(source.data(), source.size()),
        std::span<const std::uint8_t>(seed_.data(), seed_.size()));
}

std::vector<std::uint8_t> BrotherBlockEncoder::flush_band() {
    std::size_t total_line_bytes = 0;
    for (const auto& l : band_) {
        total_line_bytes += l.size();
    }
    // Block: <N>w\x00<L><concatenated lines>
    // N = total_line_bytes + 2 (inclui \x00 e L bytes)
    const std::size_t N = total_line_bytes + 2;
    const std::size_t L = band_.size();

    std::string header = std::to_string(N) + "w";
    std::vector<std::uint8_t> out(header.begin(), header.end());
    out.push_back(0x00);
    out.push_back(static_cast<std::uint8_t>(L));
    for (const auto& l : band_) {
        out.insert(out.end(), l.begin(), l.end());
    }
    band_.clear();
    return out;
}

std::vector<std::uint8_t>
BrotherBlockEncoder::encode(const PrintJob& job) {
    std::vector<std::uint8_t> out;
    auto begin = begin_stream();
    out.insert(out.end(), begin.begin(), begin.end());
    auto body = process_chunk(job.raw_data);
    out.insert(out.end(), body.begin(), body.end());
    auto end = end_stream();
    out.insert(out.end(), end.begin(), end.end());
    return out;
}
