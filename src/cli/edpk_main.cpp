// brhll1222-edpk: CLI para inspecionar e (eventualmente) decriptar
// containers Brother EDPK. Spec do wire format em
// docs/research/cryptopjl_protocol.md.
//
// Subcomandos:
//   inspect <file>     parse wire CRYPTOPJL, dump header + n-chunks.
//   decrypt <file>     skeleton (aguarda spec exata Auth*Item TLV).
//   encrypt <file>     skeleton.
//   verify <file>      valida wire integrity (header 128B, chunks ok).
//
// Status: skeleton funcional para inspect/verify (wire format só);
// decrypt/encrypt completos requerem test vector EDPK real para
// validar parse de Auth*Item interno (E22.1.2 follow-up).

#include "../infra/crypto/BrCryptoPjl.hpp"

#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using brhll1222::crypto::BrCryptoPjl;

namespace {

std::vector<std::uint8_t> read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        return {};
    }
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

void usage(const char* argv0) {
    std::cout << "Usage: " << argv0 << " <subcommand> [args]\n"
              << "\n"
              << "Subcomandos:\n"
              << "  inspect <file>     Parse wire CRYPTOPJL + dump structure\n"
              << "  verify <file>      Valida wire integrity\n"
              << "  decrypt <file>     [SKELETON] Decrypt ekek1 (precisa spec\n"
              << "                     byte-exata Auth*Item; vide docs/research/cryptopjl_protocol.md)\n"
              << "  encrypt <file>     [SKELETON] Encrypt ekek3\n"
              << "\n"
              << "Spec wire: docs/research/cryptopjl_protocol.md\n";
}

int cmd_inspect(const std::string& path) {
    const auto data = read_file(path);
    if (data.empty()) {
        std::cerr << "ERROR: arquivo vazio ou não-legível: " << path << "\n";
        return 1;
    }
    const auto wire = BrCryptoPjl::parse_cryptopjl_wire(data);
    if (wire.challenge_header.empty()) {
        std::cerr << "ERROR: não é wire CRYPTOPJL válido (sem marker ENTER LANGUAGE=CRYPTOPJL)\n";
        return 2;
    }
    std::cout << "{\n";
    std::cout << "  \"file\": \"" << path << "\",\n";
    std::cout << "  \"file_size\": " << data.size() << ",\n";
    std::cout << "  \"format\": \"CRYPTOPJL\",\n";
    std::cout << "  \"challenge_header_bytes\": "
              << wire.challenge_header.size() << ",\n";
    std::cout << "  \"challenge_header_hex_prefix\": \"";
    constexpr char kHex[] = "0123456789abcdef";
    const std::size_t preview = std::min<std::size_t>(16,
                                                       wire.challenge_header.size());
    for (std::size_t i = 0; i < preview; ++i) {
        const auto b = wire.challenge_header[i];
        std::cout << kHex[b >> 4] << kHex[b & 0x0F];
    }
    std::cout << "...\",\n";
    std::cout << "  \"chunk_count\": " << wire.chunks.size() << ",\n";
    std::cout << "  \"chunks\": [\n";
    for (std::size_t i = 0; i < wire.chunks.size(); ++i) {
        std::cout << "    {\"index\": " << i << ", \"size\": "
                  << wire.chunks[i].size() << "}";
        if (i + 1 < wire.chunks.size()) std::cout << ",";
        std::cout << "\n";
    }
    std::cout << "  ]\n";
    std::cout << "}\n";
    return 0;
}

int cmd_verify(const std::string& path) {
    const auto data = read_file(path);
    if (data.empty()) {
        std::cerr << "FAIL: arquivo não-legível\n";
        return 1;
    }
    const auto wire = BrCryptoPjl::parse_cryptopjl_wire(data);
    if (wire.challenge_header.size() != BrCryptoPjl::kChallengeHeaderBytes) {
        std::cerr << "FAIL: header challenge inválido (size="
                  << wire.challenge_header.size() << ")\n";
        return 2;
    }
    for (std::size_t i = 0; i < wire.chunks.size(); ++i) {
        if (wire.chunks[i].size() > BrCryptoPjl::kChunkMaxBytes
                                    + BrCryptoPjl::kChunkOverheadBytes) {
            std::cerr << "FAIL: chunk " << i << " exceeds max ("
                      << wire.chunks[i].size() << ")\n";
            return 3;
        }
    }
    std::cout << "OK: wire CRYPTOPJL válido, "
              << wire.chunks.size() << " chunks, "
              << "header " << wire.challenge_header.size() << "B\n";
    return 0;
}

int cmd_decrypt(const std::string& /*path*/) {
    std::cerr << "ERROR: decrypt skeleton. Spec byte-exata Auth*Item TLV\n"
              << "aguarda Ghidra de Crypto.dll wrapper. Hoje: KDF+AES-GCM\n"
              << "já implementados (vide BrCryptoPjl); falta apenas parse do\n"
              << "wire TLV interno + chamada AES-GCM com cifras chunked.\n"
              << "Vide docs/research/cryptopjl_protocol.md §status.\n";
    return 99;
}

int cmd_encrypt(const std::string& /*path*/) {
    std::cerr << "ERROR: encrypt skeleton. Mesma observação que decrypt.\n";
    return 99;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        usage(argv[0]);
        return 1;
    }
    const std::string sub = argv[1];
    if (sub == "inspect" && argc == 3) {
        return cmd_inspect(argv[2]);
    }
    if (sub == "verify" && argc == 3) {
        return cmd_verify(argv[2]);
    }
    if (sub == "decrypt" && argc == 3) {
        return cmd_decrypt(argv[2]);
    }
    if (sub == "encrypt" && argc == 3) {
        return cmd_encrypt(argv[2]);
    }
    if (sub == "--help" || sub == "-h" || sub == "help") {
        usage(argv[0]);
        return 0;
    }
    usage(argv[0]);
    return 2;
}
