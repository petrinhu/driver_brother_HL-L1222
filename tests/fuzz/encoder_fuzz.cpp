#include "infra/encoders/Mode9PclEncoder.hpp"
#include "domain/entities/PrintJob.hpp"

#include <cstdint>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    constexpr std::size_t LINE_BYTES = 64;
    Mode9PclEncoder encoder(LINE_BYTES);

    std::vector<uint8_t> chunk(data, data + size);
    auto out0 = encoder.begin_stream();
    (void)out0;
    auto out1 = encoder.process_chunk(chunk);
    (void)out1;
    auto out2 = encoder.end_stream();
    (void)out2;

    Mode9PclEncoder e2(LINE_BYTES);
    PrintJob job(0, "fuzz", chunk);
    auto out3 = e2.encode(job);
    (void)out3;

    return 0;
}
