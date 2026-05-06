#include "BrotherBlockEncoder.hpp"
#include "Mode9Codec.hpp"

#include <span>
#include <utility>

BrotherBlockEncoder::BrotherBlockEncoder(std::size_t line_bytes,
                                         std::string job_name,
                                         std::size_t lines_per_band)
    : line_bytes_(line_bytes),
      job_name_(std::move(job_name)),
      lines_per_band_(lines_per_band),
      seed_(line_bytes, 0) {}

std::vector<std::uint8_t> BrotherBlockEncoder::begin_stream() {
    std::string s;
    s += "\x1B%-12345X";
    s += "@PJL\n";
    s += "@PJL JOB NAME=\"" + job_name_ + "\"\n";
    s += "@PJL SET STRINGCODESET=UTF8\n";
    s += "@PJL SET RAS1200MODE = OFF\n";
    s += "@PJL SET RESOLUTION = 600\n";
    s += "@PJL SET ECONOMODE = OFF\n";
    s += "@PJL SET SOURCETRAY = TRAY1\n";
    s += "@PJL SET MEDIATYPE = REGULAR\n";
    s += "@PJL SET ORIENTATION = PORTRAIT\n";
    s += "@PJL SET PAGEPROTECT = AUTO\n";
    s += "@PJL ENTER LANGUAGE = PCL\n";
    // PCL setup byte-exato matching official capture
    s += "\x1B" "E";
    s += "\x1B&l26a6d1E";
    s += "\x1B&l1001H";
    s += "\x1B&u600D";
    s += "\x1B*t600R";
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
    tail += "@PJL EOJ NAME=\"" + job_name_ + "\"\n";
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
