#include "Mode9PclEncoder.hpp"
#include "Mode9Codec.hpp"

#include <span>
#include <string>

Mode9PclEncoder::Mode9PclEncoder(std::size_t line_bytes,
                                 std::uint16_t resolution_dpi,
                                 std::uint8_t pcl_paper_size)
    : line_bytes_(line_bytes),
      resolution_dpi_(resolution_dpi),
      pcl_paper_size_(pcl_paper_size),
      seed_(line_bytes, 0) {}

std::vector<std::uint8_t> Mode9PclEncoder::begin_stream() {
    std::string s;
    s += "\x1B%-12345X";
    s += "@PJL JOB NAME=\"DRV_JOB\"\n";
    s += "@PJL SET RESOLUTION=" + std::to_string(resolution_dpi_) + "\n";
    s += "@PJL ENTER LANGUAGE=PCL\n";
    s += "\x1B" "E";
    s += "\x1B&u" + std::to_string(resolution_dpi_) + "D";
    s += "\x1B&l" + std::to_string(static_cast<int>(pcl_paper_size_)) + "A";
    s += "\x1B*t" + std::to_string(resolution_dpi_) + "R";
    s += "\x1B*r0F";
    s += "\x1B*r" + std::to_string(line_bytes_ * 8) + "S";
    s += "\x1B*b9M";
    s += "\x1B*r1A";
    return {s.begin(), s.end()};
}

std::vector<std::uint8_t>
Mode9PclEncoder::process_chunk(const std::vector<std::uint8_t>& chunk) {
    buffer_.insert(buffer_.end(), chunk.begin(), chunk.end());

    std::vector<std::uint8_t> out;
    while (buffer_.size() >= line_bytes_) {
        std::vector<std::uint8_t> line(buffer_.begin(),
                                       buffer_.begin() + static_cast<std::ptrdiff_t>(line_bytes_));
        buffer_.erase(buffer_.begin(),
                      buffer_.begin() + static_cast<std::ptrdiff_t>(line_bytes_));
        auto row = encode_line_to_pcl(line);
        out.insert(out.end(), row.begin(), row.end());
    }
    return out;
}

std::vector<std::uint8_t> Mode9PclEncoder::end_stream() {
    std::vector<std::uint8_t> out;

    // Flush partial line: zero-pad até completar line_bytes_
    if (!buffer_.empty()) {
        buffer_.resize(line_bytes_, 0);
        auto row = encode_line_to_pcl(buffer_);
        out.insert(out.end(), row.begin(), row.end());
        buffer_.clear();
    }

    std::string s;
    s += "\x1B*rC";
    s += "\x1B" "E";
    s += "\x1B%-12345X";
    out.insert(out.end(), s.begin(), s.end());
    return out;
}

std::vector<std::uint8_t> Mode9PclEncoder::encode_line_to_pcl(
    const std::vector<std::uint8_t>& source) {
    auto compressed = Mode9Codec::encode_line(
        std::span<const std::uint8_t>(source.data(), source.size()),
        std::span<const std::uint8_t>(seed_.data(), seed_.size()));
    seed_ = source;

    if (compressed.empty()) {
        // Mode9 hit MAX_COMMANDS_PER_LINE; degrade gracefully by emitting
        // a literal row (compression mode 0) for this line.
        std::string fallback;
        fallback += "\x1B*b0M";
        fallback += "\x1B*b" + std::to_string(source.size()) + "W";
        std::vector<std::uint8_t> row(fallback.begin(), fallback.end());
        row.insert(row.end(), source.begin(), source.end());
        // restore Mode 9 for subsequent lines
        std::string restore = "\x1B*b9M";
        row.insert(row.end(), restore.begin(), restore.end());
        return row;
    }

    std::string header = "\x1B*b" + std::to_string(compressed.size()) + "W";
    std::vector<std::uint8_t> row(header.begin(), header.end());
    row.insert(row.end(), compressed.begin(), compressed.end());
    return row;
}

std::vector<std::uint8_t> Mode9PclEncoder::encode(const PrintJob& job) {
    std::vector<std::uint8_t> out;
    auto begin = begin_stream();
    out.insert(out.end(), begin.begin(), begin.end());
    auto body = process_chunk(job.raw_data);
    out.insert(out.end(), body.begin(), body.end());
    auto end = end_stream();
    out.insert(out.end(), end.begin(), end.end());
    return out;
}
