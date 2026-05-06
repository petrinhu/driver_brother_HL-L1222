#include "infra/usb/PjlResponseParser.hpp"

#include <gtest/gtest.h>

#include <string>

TEST(PjlResponseParserTest, EmptyBufferYieldsZeroResponses) {
    auto rs = PjlResponseParser::parse(std::string_view{""});
    EXPECT_TRUE(rs.empty());
}

TEST(PjlResponseParserTest, OnlyWhitespaceYieldsZeroResponses) {
    auto rs = PjlResponseParser::parse("\r\n\f\f\n\r");
    EXPECT_TRUE(rs.empty());
}

TEST(PjlResponseParserTest, SimpleInfoStatusResponse) {
    const std::string buf =
        "@PJL INFO STATUS\r\n"
        "CODE=10001\r\n"
        "DISPLAY=\"READY           \"\r\n"
        "ONLINE=TRUE\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 1U);
    EXPECT_EQ(rs[0].command, "INFO STATUS");
    EXPECT_TRUE(rs[0].args.empty());
    EXPECT_EQ(rs[0].fields["CODE"], "10001");
    EXPECT_EQ(rs[0].fields["DISPLAY"], "READY           ");
    EXPECT_EQ(rs[0].fields["ONLINE"], "TRUE");
}

TEST(PjlResponseParserTest, MultipleResponsesSeparatedByFormFeed) {
    const std::string buf =
        "@PJL INFO STATUS\r\n"
        "CODE=10001\r\n"
        "ONLINE=TRUE\r\n"
        "\f"
        "@PJL INFO PAGECOUNT\r\n"
        "PAGECOUNT=7855\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 2U);
    EXPECT_EQ(rs[0].command, "INFO STATUS");
    EXPECT_EQ(rs[0].fields["CODE"], "10001");
    EXPECT_EQ(rs[1].command, "INFO PAGECOUNT");
    EXPECT_EQ(rs[1].fields["PAGECOUNT"], "7855");
}

TEST(PjlResponseParserTest, InfoIdResponseCarriesQuotedValueAsArg) {
    // INFO ID format real: @PJL INFO ID\r\n"Brother HL-L1222:84UN11:Ver1.00"\r\n
    // O quoted é uma "field-less" line; nosso parser põe em fields se houver
    // '=', caso contrário ignora. Testamos comportamento esperado.
    const std::string buf =
        "@PJL INFO ID\r\n"
        "\"Brother HL-L1222:84UN11:Ver1.00\"\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 1U);
    EXPECT_EQ(rs[0].command, "INFO ID");
    // Sem '=' na linha de identidade; fields fica vazio.
    EXPECT_TRUE(rs[0].fields.empty());
}

TEST(PjlResponseParserTest, BrFirmwareCompoundFields) {
    const std::string buf =
        "@PJL INFO BRFIRMWARE\r\n"
        "MODEL=\"HL-L1222\"\r\n"
        "SERIAL=\"U67645H4L127295\"\r\n"
        "SPEC=\"\"\r\n"
        "FIRMID=\"MAIN\"\r\n"
        "FIRMVER=\"1.00\"\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 1U);
    EXPECT_EQ(rs[0].command, "INFO BRFIRMWARE");
    EXPECT_EQ(rs[0].fields["MODEL"], "HL-L1222");
    EXPECT_EQ(rs[0].fields["SERIAL"], "U67645H4L127295");
    EXPECT_EQ(rs[0].fields["FIRMID"], "MAIN");
    EXPECT_EQ(rs[0].fields["FIRMVER"], "1.00");
}

TEST(PjlResponseParserTest, DinquireResponse) {
    const std::string buf =
        "@PJL DINQUIRE BRMODELCODE\r\n"
        "BRMODELCODE=84UN11\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 1U);
    EXPECT_EQ(rs[0].command, "DINQUIRE BRMODELCODE");
    EXPECT_EQ(rs[0].fields["BRMODELCODE"], "84UN11");
}

TEST(PjlResponseParserTest, ToleratesLfWithoutCr) {
    const std::string buf = "@PJL INFO STATUS\nCODE=10001\nONLINE=TRUE\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 1U);
    EXPECT_EQ(rs[0].command, "INFO STATUS");
    EXPECT_EQ(rs[0].fields["CODE"], "10001");
}

TEST(PjlResponseParserTest, IgnoresStrayLeadingNoise) {
    const std::string buf =
        "junk before\r\n"
        "@PJL INFO PAGECOUNT\r\n"
        "PAGECOUNT=42\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 1U);
    EXPECT_EQ(rs[0].command, "INFO PAGECOUNT");
    EXPECT_EQ(rs[0].fields["PAGECOUNT"], "42");
}

TEST(PjlResponseParserTest, UStatusEvent) {
    const std::string buf =
        "@PJL USTATUS DEVICE\r\n"
        "CODE=10006\r\n"
        "DISPLAY=\"PRINTING        \"\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 1U);
    EXPECT_EQ(rs[0].command, "USTATUS DEVICE");
    EXPECT_EQ(rs[0].fields["CODE"], "10006");
    EXPECT_EQ(rs[0].fields["DISPLAY"], "PRINTING        ");
}
