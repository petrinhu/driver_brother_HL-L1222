#include "domain/entities/JobConfig.hpp"
#include "domain/entities/PrintJob.hpp"
#include "infra/encoders/BrotherBlockEncoder.hpp"

#include <cstdint>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    constexpr std::size_t LINE_BYTES = 64;
    JobConfig cfg;
    BrotherBlockEncoder encoder(LINE_BYTES, cfg, /*lines_per_band=*/128);

    std::vector<uint8_t> chunk(data, data + size);
    auto out0 = encoder.begin_stream();
    (void)out0;
    auto out1 = encoder.process_chunk(chunk);
    (void)out1;
    auto out2 = encoder.end_stream();
    (void)out2;

    BrotherBlockEncoder e2(LINE_BYTES, cfg, /*lines_per_band=*/128);
    PrintJob job(0, "fuzz", chunk);
    auto out3 = e2.encode(job);
    (void)out3;

    return 0;
}
