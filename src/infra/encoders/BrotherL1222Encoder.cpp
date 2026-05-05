#include "BrotherL1222Encoder.hpp"
#include <iterator>

std::vector<uint8_t> BrotherL1222Encoder::encode(const PrintJob& job) {
    if (job.raw_data.empty()) return {};

    std::vector<uint8_t> encoded;
    for (uint8_t b : job.raw_data) {
        auto chunk_result = process_chunk({b});
        encoded.insert(encoded.end(), chunk_result.begin(), chunk_result.end());
    }
    
    // Flush final
    if (last_byte_) {
        encoded.push_back(count_);
        encoded.push_back(*last_byte_);
        last_byte_ = std::nullopt;
        count_ = 0;
    }
    
    return wrap_pjl(encoded);
}

std::vector<uint8_t> BrotherL1222Encoder::begin_stream() {
    return {PJL_HEADER.begin(), PJL_HEADER.end()};
}

std::vector<uint8_t> BrotherL1222Encoder::end_stream() {
    std::vector<uint8_t> result;
    if (last_byte_) {
        result.push_back(count_);
        result.push_back(*last_byte_);
        last_byte_ = std::nullopt;
        count_ = 0;
    }
    result.insert(result.end(), PJL_FOOTER.begin(), PJL_FOOTER.end());
    return result;
}

std::vector<uint8_t> BrotherL1222Encoder::process_chunk(const std::vector<uint8_t>& chunk) {
    std::vector<uint8_t> result;
    for (uint8_t b : chunk) {
        if (last_byte_ && b == *last_byte_ && count_ < 255) {
            count_++;
        } else {
            if (last_byte_) {
                result.push_back(count_);
                result.push_back(*last_byte_);
            }
            last_byte_ = b;
            count_ = 1;
        }
    }
    return result;
}

std::vector<uint8_t> BrotherL1222Encoder::wrap_pjl(const std::vector<uint8_t>& raster_data) {
    std::vector<uint8_t> result;
    result.insert(result.end(), PJL_HEADER.begin(), PJL_HEADER.end());
    result.insert(result.end(), raster_data.begin(), raster_data.end());
    result.insert(result.end(), PJL_FOOTER.begin(), PJL_FOOTER.end());
    return result;
}
