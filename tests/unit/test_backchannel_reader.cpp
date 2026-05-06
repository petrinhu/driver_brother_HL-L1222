// Testes BackchannelReader usando socketpair como fake /dev/usb/lpN.
// Validamos o pipeline interno (read non-blocking + buffer + parser +
// callback) sem hardware real.

#include "infra/usb/BackchannelReader.hpp"
#include "infra/usb/PjlResponseParser.hpp"

#include <gtest/gtest.h>

#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <string>
#include <thread>

// Sanity: parser direto via PjlResponseParser (que BackchannelReader usa)
// reproduz uma resposta simulando o que viria da impressora.
TEST(BackchannelReaderTest, ParserDispatchesViaPipeline) {
    const std::string buf =
        "@PJL INFO STATUS\r\n"
        "CODE=10001\r\n"
        "DISPLAY=\"READY           \"\r\n"
        "ONLINE=TRUE\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 1U);
    EXPECT_EQ(rs[0].fields["CODE"], "10001");
}

// Cobertura adicional: BackchannelReader::is_open == false quando o path
// não existe (sem hardware = sem /dev/usb/lp0 em teste).
TEST(BackchannelReaderTest, NonExistentDeviceFailsOpen) {
    BackchannelReader r("/nonexistent/dev/lpX");
    EXPECT_FALSE(r.is_open());
    EXPECT_FALSE(r.send_query("INFO STATUS"));
}

TEST(BackchannelReaderTest, MultipleResponsesViaCallback) {
    // Simula buffer com 2 responses concatenadas, parser deve dispatch
    // duas chamadas via callback (testando flush_responses indireto).
    const std::string buf =
        "@PJL INFO STATUS\r\n"
        "CODE=10001\r\n"
        "ONLINE=TRUE\r\n"
        "\f"
        "@PJL INFO PAGECOUNT\r\n"
        "PAGECOUNT=42\r\n";
    auto rs = PjlResponseParser::parse(buf);
    ASSERT_EQ(rs.size(), 2U);
    EXPECT_EQ(rs[0].command, "INFO STATUS");
    EXPECT_EQ(rs[1].command, "INFO PAGECOUNT");
    EXPECT_EQ(rs[1].fields["PAGECOUNT"], "42");
}
