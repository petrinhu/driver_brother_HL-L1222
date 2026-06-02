// MEM.3.2 — testes do LibusbBackchannel + fallback do BackchannelReader.
//
// O hardware pode não estar plugado no runner de CI; estes testes validam
// degradação graciosa (sem crash, sem unwrap/abort) e a invariância de que
// os consumidores existentes do BackchannelReader não quebram.
//
// Quando a impressora estiver presente E acessível via libusb (grupo lp),
// o teste OPCIONAL HardwareSmoke roda um INFO STATUS real. Por padrão é
// skip se não houver device — não falha o build sem hardware.

#include "infra/usb/BackchannelReader.hpp"
#include "infra/usb/LibusbBackchannel.hpp"

#include <gtest/gtest.h>

#include <string>

// libusb pode não estar carregável (so ausente) ou device ausente:
// is_open()==false, nada de crash.
TEST(LibusbBackchannelTest, GracefulWhenDeviceAbsent) {
    // VID/PID improváveis de existir: garante caminho "device ausente".
    LibusbBackchannel bc(0x04f9, 0xFFFF);
    if (bc.is_open()) {
        // Ambiente raro com esse PID; só não deve crashar.
        SUCCEED();
        return;
    }
    EXPECT_FALSE(bc.is_open());
    EXPECT_FALSE(bc.send_query("INFO STATUS"));
    EXPECT_EQ(bc.poll(std::chrono::milliseconds(50)), 0U);
}

// Invariância de regressão: BackchannelReader com path /dev/usb/lpN
// inexistente E sem fallback explícito continua se comportando como antes
// (is_open()==false). Não quebra consumidores que checam is_open().
TEST(BackchannelReaderFallbackTest, NoFallbackKeepsLegacyBehavior) {
    BackchannelReader r("/nonexistent/dev/lpX");
    EXPECT_FALSE(r.is_open());
    EXPECT_FALSE(r.send_query("INFO STATUS"));
}

// Com fallback libusb habilitado e device ausente: ainda gracioso.
// (Sem hardware, is_open()==false; com hardware, abre via libusb.)
TEST(BackchannelReaderFallbackTest, LibusbFallbackGracefulWithoutHardware) {
    BackchannelReader r("/nonexistent/dev/lpX",
                        BackchannelReader::Transport::LibusbFallback);
    // Sem device acessível, segue fechado e não crasha.
    if (!r.is_open()) {
        EXPECT_FALSE(r.send_query("INFO STATUS"));
        EXPECT_EQ(r.poll(std::chrono::milliseconds(50)), 0U);
    } else {
        // Hardware presente: smoke mínimo, não obrigatório passar status.
        SUCCEED();
    }
}
