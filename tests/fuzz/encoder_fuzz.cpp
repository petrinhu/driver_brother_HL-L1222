#include "infra/encoders/BrotherL1222Encoder.hpp"
#include "domain/entities/PrintJob.hpp"
#include <cstdint>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    BrotherL1222Encoder encoder;

    std::vector<uint8_t> chunk(data, data + size);
    auto out1 = encoder.process_chunk(chunk);
    (void)out1;

    PrintJob job(0, "fuzz", chunk);
    auto out2 = encoder.encode(job);
    (void)out2;

    return 0;
}
