#include "CupsGateway.hpp"
#include <iostream>
#include <iterator>

std::vector<uint8_t> CupsGateway::read_job_data() {
    return std::vector<uint8_t>(
        (std::istreambuf_iterator<char>(std::cin)),
        std::istreambuf_iterator<char>()
    );
}

std::vector<uint8_t> CupsGateway::read_next_chunk(size_t chunk_size) {
    std::vector<uint8_t> buffer(chunk_size);
    std::cin.read(reinterpret_cast<char*>(buffer.data()), chunk_size);
    buffer.resize(std::cin.gcount());
    return buffer;
}
