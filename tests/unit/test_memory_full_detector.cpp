// MEM.3.2 — testes do MemoryFullDetector.
//
// O detector é a unidade pura que decide, a partir de um buffer de
// back-channel PJL (como entregue por cupsBackChannelRead no filtro CUPS,
// ou por libusb EP 0x82 nos consumidores standalone), se a impressora
// reportou MEMORY FULL (CODE=30016). Testado sem CUPS e sem hardware:
// alimentamos buffers crus simulando o que viria do device.

#include "infra/cups/MemoryFullDetector.hpp"

#include <gtest/gtest.h>

#include <string>

// USTATUS DEVICE com CODE=30016 → detecta MEMORY FULL.
TEST(MemoryFullDetectorTest, DetectsMemoryFullFromUstatus) {
    MemoryFullDetector det;
    const std::string buf =
        "@PJL USTATUS DEVICE\r\n"
        "CODE=30016\r\n"
        "DISPLAY=\"MEMORY FULL     \"\r\n";
    EXPECT_TRUE(det.feed(buf));
    EXPECT_TRUE(det.memory_full());
    EXPECT_EQ(det.last_code(), 30016U);
}

// INFO STATUS também carrega CODE; detector deve cobrir ambos.
TEST(MemoryFullDetectorTest, DetectsMemoryFullFromInfoStatus) {
    MemoryFullDetector det;
    const std::string buf =
        "@PJL INFO STATUS\r\n"
        "CODE=30016\r\n"
        "ONLINE=TRUE\r\n";
    EXPECT_TRUE(det.feed(buf));
    EXPECT_TRUE(det.memory_full());
}

// Status normal (READY) NÃO dispara falso-positivo.
TEST(MemoryFullDetectorTest, ReadyDoesNotTrigger) {
    MemoryFullDetector det;
    const std::string buf =
        "@PJL USTATUS DEVICE\r\n"
        "CODE=10001\r\n"
        "DISPLAY=\"READY           \"\r\n";
    EXPECT_FALSE(det.feed(buf));
    EXPECT_FALSE(det.memory_full());
    EXPECT_EQ(det.last_code(), 10001U);
}

// Sequência PRINTING → MEMORY FULL em chunks separados (back-channel é
// laggy/assíncrono): detector é stateful e dispara no chunk que carrega o
// 30016, permanecendo "sticky" depois.
TEST(MemoryFullDetectorTest, StickyAcrossChunks) {
    MemoryFullDetector det;
    EXPECT_FALSE(det.feed("@PJL USTATUS DEVICE\r\nCODE=10006\r\n"));
    EXPECT_FALSE(det.memory_full());
    EXPECT_TRUE(det.feed("@PJL USTATUS DEVICE\r\nCODE=30016\r\n"));  // edge
    EXPECT_TRUE(det.memory_full());
    // Chunk posterior com status diferente não "limpa" o latch. feed()
    // retorna false (não é mais um edge), mas memory_full() segue true.
    EXPECT_FALSE(det.feed("@PJL USTATUS DEVICE\r\nCODE=10001\r\n"));
    EXPECT_TRUE(det.memory_full());
}

// Frame fragmentado entre chamadas (a linha CODE chega cortada). O
// detector mantém um prefixo residual e remonta.
TEST(MemoryFullDetectorTest, HandlesFragmentedFrame) {
    MemoryFullDetector det;
    EXPECT_FALSE(det.feed("@PJL USTATUS DEVICE\r\nCO"));
    EXPECT_TRUE(det.feed("DE=30016\r\n"));
    EXPECT_TRUE(det.memory_full());
}

// Buffer vazio / ruído: não detecta, não quebra.
TEST(MemoryFullDetectorTest, EmptyAndNoiseAreSafe) {
    MemoryFullDetector det;
    EXPECT_FALSE(det.feed(""));
    EXPECT_FALSE(det.feed("\x00\x01garbage no pjl here"));
    EXPECT_FALSE(det.memory_full());
}

// A mensagem de erro user-facing é específica e estável (CUPS captura no
// stderr do filtro e mostra no job).
TEST(MemoryFullDetectorTest, ErrorMessageIsSpecific) {
    const std::string msg = MemoryFullDetector::error_message();
    EXPECT_NE(msg.find("MEMORY FULL"), std::string::npos);
    EXPECT_NE(msg.find("30016"), std::string::npos);
    EXPECT_NE(msg.find("300"), std::string::npos);  // sugere 300 dpi
}
