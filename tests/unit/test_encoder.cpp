#include <gtest/gtest.h>
#include "../../src/infra/encoders/BrotherL1222Encoder.hpp"

TEST(BrotherL1222EncoderTest, RLECompressionWithPJL) {
    BrotherL1222Encoder encoder;
    PrintJob job(2, "rle_job", {0xAA, 0xAA, 0xAA, 0xAA, 0xAA});
    
    auto encoded = encoder.encode(job);
    
    // Verifica se tem PJL Header
    std::string encoded_str(encoded.begin(), encoded.end());
    EXPECT_NE(encoded_str.find("@PJL JOB"), std::string::npos);
    
    // Verifica o RLE: 5 bytes iguais (0xAA) -> [5, 0xAA]
    // O RLE deve estar após o header.
    // Simplificando: a sequência {5, 0xAA} deve estar presente no final, antes do footer
    bool rle_found = false;
    for(size_t i = 0; i < encoded.size() - 2; ++i) {
        if(encoded[i] == 5 && encoded[i+1] == 0xAA) {
            rle_found = true;
            break;
        }
    }
    EXPECT_TRUE(rle_found);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
