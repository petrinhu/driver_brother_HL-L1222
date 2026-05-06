#include "infra/brcustom/BrcmPackage.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

namespace {

bool contains(const std::vector<std::uint8_t>& haystack,
              const std::string& needle) {
    return std::search(haystack.begin(), haystack.end(),
                       needle.begin(), needle.end()) != haystack.end();
}

}  // namespace

TEST(BrcmPackageTest, EncodeReadCommandHasFraming) {
    BrcmPackage pkg;
    pkg.header.command = BrcmCommand::Read;
    pkg.data = {'k', 'e', 'y'};

    auto out = BrcmPackageEncoder::encode(pkg);
    EXPECT_TRUE(contains(out, "\x1B%-12345X"));
    EXPECT_TRUE(contains(out, "@PJL ENTER LANGUAGE=BRCUSTOMMODE"));
    EXPECT_TRUE(contains(out, "BRCM0001"));
    EXPECT_TRUE(contains(out, "begin_header{command=R,reboot=0,size=3,archive=F,encrypt=F}end_header"));
    EXPECT_TRUE(contains(out, "begin_data{key}end_data"));
}

TEST(BrcmPackageTest, EncodeWriteWithReboot) {
    BrcmPackage pkg;
    pkg.header.command = BrcmCommand::Write;
    pkg.header.reboot = true;
    pkg.data = {0x01, 0x02, 0x03};

    auto out = BrcmPackageEncoder::encode(pkg);
    EXPECT_TRUE(contains(out, "command=W,reboot=1,size=3,archive=F,encrypt=F"));
}

TEST(BrcmPackageTest, EncodeArchiveAndEncryptFlags) {
    BrcmPackage pkg;
    pkg.header.command = BrcmCommand::Write;
    pkg.header.archive = true;
    pkg.header.encrypt = true;
    pkg.data.assign(8, 0xAA);

    auto out = BrcmPackageEncoder::encode(pkg);
    EXPECT_TRUE(contains(out, "archive=T,encrypt=T"));
}

TEST(BrcmPackageTest, RoundtripWriteCommand) {
    BrcmPackage in;
    in.header.command = BrcmCommand::Write;
    in.header.reboot = false;
    in.data = {'a', 'b', 'c', 0x00, 0xFF};

    auto bytes = BrcmPackageEncoder::encode(in);
    auto out = BrcmPackageDecoder::decode(bytes);

    EXPECT_EQ(out.header.command, BrcmCommand::Write);
    EXPECT_EQ(out.data, in.data);
}

TEST(BrcmPackageTest, DecodesAckResponseWithErrorCode) {
    std::string wire =
        "\x1B%-12345X@PJL\r\n@PJL ENTER LANGUAGE=BRCUSTOMMODE\r\n"
        "BRCM0001\r\n"
        "begin_header{command=A,reboot=0,size=0,archive=F,encrypt=F,errorcode=6}end_header"
        "\r\nbegin_data{}end_data\x1B%-12345X";
    std::vector<std::uint8_t> bytes(wire.begin(), wire.end());
    auto pkg = BrcmPackageDecoder::decode(bytes);
    EXPECT_EQ(pkg.header.command, BrcmCommand::Ack);
    EXPECT_EQ(pkg.header.error_code, BrcmErrorCode::NotFound);
    EXPECT_TRUE(pkg.data.empty());
}

TEST(BrcmPackageTest, ErrorCodesEnumExhaustive) {
    EXPECT_EQ(static_cast<int>(BrcmErrorCode::None), 0);
    EXPECT_EQ(static_cast<int>(BrcmErrorCode::AttributeError), 12);
}

TEST(BrcmPackageTest, DecodeMalformedThrows) {
    std::vector<std::uint8_t> garbage = {'x', 'y', 'z'};
    EXPECT_THROW((void)BrcmPackageDecoder::decode(garbage), std::runtime_error);
}

TEST(BrcmPackageTest, RoundtripEmptyData) {
    BrcmPackage in;
    in.header.command = BrcmCommand::Read;
    auto bytes = BrcmPackageEncoder::encode(in);
    auto out = BrcmPackageDecoder::decode(bytes);
    EXPECT_TRUE(out.data.empty());
    EXPECT_EQ(out.header.command, BrcmCommand::Read);
}
