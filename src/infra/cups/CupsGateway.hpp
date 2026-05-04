#ifndef CUPS_GATEWAY_HPP
#define CUPS_GATEWAY_HPP

#include <vector>
#include <cstdint>
#include <iostream>

class CupsGateway {
public:
    std::vector<uint8_t> read_job_data();
    std::vector<uint8_t> read_next_chunk(size_t chunk_size);
};

#endif // CUPS_GATEWAY_HPP
