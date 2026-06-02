#include "MemoryFullDetector.hpp"

#include "../usb/PjlResponseParser.hpp"
#include "../usb/UsbFlowController.hpp"

#include <cstdlib>

namespace {

// Procura o último \n ou \f no buffer. Parseamos só até o último
// terminador de linha completo; o resto (frame fragmentado) fica em
// pending_ para o próximo feed. Evita parsear "CODE=300" e perder o "16".
std::size_t last_line_boundary(std::string_view s) {
    for (std::size_t i = s.size(); i > 0; --i) {
        const char c = s[i - 1];
        if (c == '\n' || c == '\f') return i;  // posição após o terminador
    }
    return 0;
}

std::uint32_t parse_code(const std::string& v) {
    if (v.empty()) return 0;
    char* end = nullptr;
    const unsigned long n = std::strtoul(v.c_str(), &end, 10);
    if (end == v.c_str()) return 0;
    return static_cast<std::uint32_t>(n);
}

// Fail-safe: varre o buffer por TODA ocorrência de "CODE=NNNNN",
// independente do framing PJL. Necessário porque o back-channel é
// fragmentado: o cabeçalho "@PJL USTATUS DEVICE" pode ter sido consumido
// numa janela anterior, deixando só "CODE=30016" no resíduo. O parser PJL
// completo ignoraria essa linha órfã; aqui não. Retorna o último CODE
// visto (0 se nenhum) e seta found_memfull se algum == MEMORY_FULL_CODE.
std::uint32_t scan_codes(std::string_view s, bool& found_memfull) {
    std::uint32_t last = 0;
    std::size_t pos = 0;
    static constexpr std::string_view kKey = "CODE=";
    while ((pos = s.find(kKey, pos)) != std::string_view::npos) {
        pos += kKey.size();
        std::size_t end = pos;
        while (end < s.size() && s[end] >= '0' && s[end] <= '9') ++end;
        if (end > pos) {
            const std::uint32_t code = static_cast<std::uint32_t>(
                std::strtoul(std::string(s.substr(pos, end - pos)).c_str(),
                             nullptr, 10));
            last = code;
            if (code == MemoryFullDetector::MEMORY_FULL_CODE) {
                found_memfull = true;
            }
        }
        pos = end;
    }
    return last;
}

}  // namespace

bool MemoryFullDetector::feed(std::string_view chunk) {
    if (chunk.empty()) return false;

    pending_.append(chunk.data(), chunk.size());

    const std::size_t boundary = last_line_boundary(pending_);
    if (boundary == 0) {
        // Nenhuma linha completa ainda; segura tudo e espera mais bytes.
        // Guard: não deixar pending_ crescer sem limite com lixo sem
        // terminador (back-channel mal-comportado). 64 KB é folgado pra
        // qualquer frame USTATUS real (dezenas de bytes).
        constexpr std::size_t kMaxPending = 64UL * 1024UL;
        if (pending_.size() > kMaxPending) {
            pending_.clear();
        }
        return false;
    }

    const std::string_view parseable(pending_.data(), boundary);
    const bool was_full = memory_full_;

    // Caminho 1 (estruturado): parse PJL completo. Cobre o caso comum em
    // que o frame "@PJL ... \r\n CODE=NNN \r\n" chega íntegro e dá o
    // last_code_ com fidelidade de resposta.
    const auto responses = PjlResponseParser::parse(parseable);
    for (const auto& r : responses) {
        const auto it = r.fields.find("CODE");
        if (it == r.fields.end()) continue;
        const std::uint32_t code = parse_code(it->second);
        if (code != 0) last_code_ = code;
        if (UsbFlowController::is_memory_full(code)) {
            memory_full_ = true;
        }
    }

    // Caminho 2 (fail-safe): varredura crua de CODE= sobre a mesma janela.
    // Pega CODE órfão (cabeçalho @PJL consumido em janela anterior por
    // fragmentação). Autoritativo pra detecção; o oráculo não pode perder
    // um 30016 por causa de framing.
    bool raw_memfull = false;
    const std::uint32_t raw_last = scan_codes(parseable, raw_memfull);
    if (raw_last != 0) last_code_ = raw_last;
    if (raw_memfull) memory_full_ = true;

    // Mantém o resto não-terminado pra próxima rodada.
    pending_.erase(0, boundary);

    return memory_full_ && !was_full;  // edge: detectou agora.
}

std::string MemoryFullDetector::error_message() {
    return "rastertobrother: impressora reportou MEMORY FULL (CODE=30016) "
           "- pagina densa excede 1 MB RAM; considere imprimir em 300 dpi";
}
