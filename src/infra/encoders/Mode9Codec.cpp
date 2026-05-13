#include "Mode9Codec.hpp"

#include <algorithm>
#include <stdexcept>

namespace {

constexpr std::uint8_t CMD_REPLACE = 0x80;
constexpr std::uint8_t OFF_FILL_REPLACE = 0x60;   // 3 << 5
constexpr std::uint8_t OFF_FILL_INSERT  = 0x78;   // 15 << 3
constexpr std::uint8_t OVERFLOW_BYTE    = 0xFF;

// Encoda offset+count no byte de comando + bytes opcionais.
// Pré: com[0] já está com bit 7 setado conforme modo (0x80 ou 0x00).
// Devolve total de bytes usados (control + overflow), excluindo data.
std::size_t encode_optional(std::uint8_t* com, int off, int cnt) {
    std::size_t com_c = 1;

    if (com[0] == CMD_REPLACE) {
        // ===== REPLACE =====
        // Offset bits 5-7 (3 bits). Inline 0..3.
        if (off < 3) {
            com[0] |= static_cast<std::uint8_t>(off << 5);
        } else {
            com[0] |= OFF_FILL_REPLACE;
            int o = off - 3;
            while (o >= OVERFLOW_BYTE) {
                com[com_c++] = OVERFLOW_BYTE;
                o -= OVERFLOW_BYTE;
            }
            com[com_c++] = static_cast<std::uint8_t>(o);
        }

        // Count bits 0-4 (5 bits). Encoded = cnt - 2. Inline 0..30.
        const int enc = cnt - 2;
        if (enc < 31) {
            com[0] |= static_cast<std::uint8_t>(enc);
        } else {
            com[0] |= 0x1F;
            int c = enc - 31;
            while (c >= OVERFLOW_BYTE) {
                com[com_c++] = OVERFLOW_BYTE;
                c -= OVERFLOW_BYTE;
            }
            com[com_c++] = static_cast<std::uint8_t>(c);
        }
    } else {
        // ===== INSERT (com[0] bit 7 = 0) =====
        // Offset bits 3-6 (4 bits). Inline 0..15.
        if (off < 15) {
            com[0] |= static_cast<std::uint8_t>(off << 3);
        } else {
            com[0] |= OFF_FILL_INSERT;
            int o = off - 15;
            while (o >= OVERFLOW_BYTE) {
                com[com_c++] = OVERFLOW_BYTE;
                o -= OVERFLOW_BYTE;
            }
            com[com_c++] = static_cast<std::uint8_t>(o);
        }

        // Count bits 0-2 (3 bits). Encoded = cnt - 1. Inline 0..6.
        const int enc = cnt - 1;
        if (enc < 7) {
            com[0] |= static_cast<std::uint8_t>(enc);
        } else {
            com[0] |= 0x07;
            int c = enc - 7;
            while (c >= OVERFLOW_BYTE) {
                com[com_c++] = OVERFLOW_BYTE;
                c -= OVERFLOW_BYTE;
            }
            com[com_c++] = static_cast<std::uint8_t>(c);
        }
    }
    return com_c;
}

// Decodifica offset/count do control + overflow bytes.
// `cur` aponta para control byte na entrada; ao retornar aponta para
// primeiro byte de data. `is_replace` indica modo. `off`/`cnt` saída.
void decode_optional(const std::uint8_t*& cur,
                     const std::uint8_t* end,
                     bool is_replace,
                     int& off,
                     int& cnt) {
    const std::uint8_t ctrl = *cur++;
    if (is_replace) {
        const std::uint8_t off_bits = (ctrl >> 5) & 0x03;
        if (off_bits < 3) {
            off = off_bits;
        } else {
            // overflow
            off = 3;
            while (cur < end && *cur == OVERFLOW_BYTE) {
                off += OVERFLOW_BYTE;
                ++cur;
            }
            if (cur >= end) {
                throw std::runtime_error("Mode9 decode: truncated offset overflow");
            }
            off += *cur++;
        }
        const std::uint8_t cnt_bits = ctrl & 0x1F;
        if (cnt_bits < 31) {
            cnt = cnt_bits + 2;
        } else {
            cnt = 31;
            while (cur < end && *cur == OVERFLOW_BYTE) {
                cnt += OVERFLOW_BYTE;
                ++cur;
            }
            if (cur >= end) {
                throw std::runtime_error("Mode9 decode: truncated count overflow");
            }
            cnt += *cur++;
            cnt += 2;
        }
    } else {
        const std::uint8_t off_bits = (ctrl >> 3) & 0x0F;
        if (off_bits < 15) {
            off = off_bits;
        } else {
            off = 15;
            while (cur < end && *cur == OVERFLOW_BYTE) {
                off += OVERFLOW_BYTE;
                ++cur;
            }
            if (cur >= end) {
                throw std::runtime_error("Mode9 decode: truncated offset overflow");
            }
            off += *cur++;
        }
        const std::uint8_t cnt_bits = ctrl & 0x07;
        if (cnt_bits < 7) {
            cnt = cnt_bits + 1;
        } else {
            cnt = 7;
            while (cur < end && *cur == OVERFLOW_BYTE) {
                cnt += OVERFLOW_BYTE;
                ++cur;
            }
            if (cur >= end) {
                throw std::runtime_error("Mode9 decode: truncated count overflow");
            }
            cnt += *cur++;
            cnt += 1;
        }
    }
}

}  // namespace

std::vector<std::uint8_t>
Mode9Codec::encode_line(std::span<const std::uint8_t> source,
                        std::span<const std::uint8_t> seed) {
    // Brother short-circuit: linha 100% zeros = 1 byte 0xFF (sentinel).
    // Wire format Brother PCL Mode 1030, confirmado byte-exato em
    // tests/fixtures/usb/brother_official_print.bin (driver oficial Brother).
    // Prior art independente: brlaser (GPL-2.0+) implementa mesmo wire format
    // pra outros modelos Brother (HL-1110/1112/1202/etc).
    if (!source.empty() &&
        std::all_of(source.begin(), source.end(),
                    [](std::uint8_t b) { return b == 0; })) {
        return {0xFF};
    }

    std::vector<std::uint8_t> out;
    out.reserve(source.size() + 16);
    out.push_back(0);  // count_byte placeholder

    // Working seed: pad com zeros se mais curto que source
    std::vector<std::uint8_t> work_seed(source.size(), 0);
    std::copy(seed.begin(), seed.begin() + std::min(seed.size(), source.size()),
              work_seed.begin());

    std::uint8_t com_buf[16];  // control + overflow bytes
    std::size_t i = 0;
    const std::size_t n = source.size();

    while (i < n) {
        if (out[0] >= MAX_COMMANDS_PER_LINE) {
            // Limite de comandos atingido. Linha em formato Mode9 ficou maior
            // que se enviada como 252 inserts; abortar (caller usa fallback).
            return {};
        }

        // Run de bytes IDÊNTICOS ao seed (vira offset).
        std::size_t off_run = 0;
        while (i < n && source[i] == work_seed[i]) {
            ++i;
            ++off_run;
        }
        if (i >= n) break;

        // Decide entre REPLACE (run de mesmo byte) vs INSERT (literal).
        // Brother spec: REPLACE (control bit 1) = data byte único repetido cnt
        // vezes. INSERT (control bit 0) = cnt bytes literais consecutivos.
        // Estratégia heurística (mesma decisão tomada por brlaser GPL para o
        // mesmo wire format Brother; convergência por design do protocolo):
        //   - Se source[i] == source[i+1] == ... (>=2 mesmo byte) E o byte
        //     difere do seed nessa região, EMITIR REPLACE para esse run.
        //   - Caso contrário, EMITIR INSERT cobrindo até o próximo "match com
        //     seed" ou início de run repetido (>=3 mesmos bytes).

        // Conta run de bytes IGUAIS (mesmo byte) que difere do seed.
        std::size_t same_run = 1;
        const std::uint8_t b0 = source[i];
        while (i + same_run < n && source[i + same_run] == b0
               && source[i + same_run] != work_seed[i + same_run]) {
            ++same_run;
        }

        if (same_run >= 2) {
            // REPLACE: 1 byte de valor repetido `same_run` vezes.
            com_buf[0] = CMD_REPLACE;
            const std::size_t com_c =
                encode_optional(com_buf, static_cast<int>(off_run),
                                static_cast<int>(same_run));
            for (std::size_t k = 0; k < com_c; ++k) {
                out.push_back(com_buf[k]);
            }
            out.push_back(b0);
            ++out[0];
            i += same_run;
        } else {
            // INSERT: literal data.
            // Estende run de literais até encontrar (a) match com seed (= novo
            // offset) ou (b) repetição de >=3 mesmo byte (= próximo REPLACE).
            std::size_t lit_run = 1;
            while (i + lit_run < n
                   && source[i + lit_run] != work_seed[i + lit_run]) {
                // Para no início de um run repetido de >=3 bytes idênticos
                // (que seria mais barato como REPLACE).
                if (i + lit_run + 2 < n
                    && source[i + lit_run] == source[i + lit_run + 1]
                    && source[i + lit_run] == source[i + lit_run + 2]
                    && source[i + lit_run] != work_seed[i + lit_run]) {
                    break;
                }
                ++lit_run;
            }

            com_buf[0] = 0x00;  // INSERT
            const std::size_t com_c =
                encode_optional(com_buf, static_cast<int>(off_run),
                                static_cast<int>(lit_run));
            for (std::size_t k = 0; k < com_c; ++k) {
                out.push_back(com_buf[k]);
            }
            for (std::size_t k = 0; k < lit_run; ++k) {
                out.push_back(source[i + k]);
            }
            ++out[0];
            i += lit_run;
        }
    }

    return out;
}

std::vector<std::uint8_t>
Mode9Codec::decode_line(std::span<const std::uint8_t> encoded,
                        std::span<const std::uint8_t> seed,
                        std::size_t expected_length) {
    if (encoded.empty()) {
        throw std::runtime_error("Mode9 decode: empty input");
    }

    // Brother short-circuit: 1 byte 0xFF = linha 100% zeros.
    if (encoded.size() == 1 && encoded[0] == 0xFF) {
        return std::vector<std::uint8_t>(expected_length, 0);
    }

    const std::uint8_t cmd_count = encoded[0];
    const std::uint8_t* cur = encoded.data() + 1;
    const std::uint8_t* end = encoded.data() + encoded.size();

    // Output line começa cópia do seed (zero-pad até expected_length).
    std::vector<std::uint8_t> out(expected_length, 0);
    const std::size_t copy_n = std::min(seed.size(), expected_length);
    std::copy_n(seed.begin(), copy_n, out.begin());

    std::size_t pos = 0;
    for (std::uint8_t k = 0; k < cmd_count; ++k) {
        if (cur >= end) {
            throw std::runtime_error("Mode9 decode: truncated command");
        }
        const std::uint8_t ctrl = *cur;
        const bool is_replace = (ctrl & 0x80) != 0;
        int off = 0, cnt = 0;
        decode_optional(cur, end, is_replace, off, cnt);
        pos += static_cast<std::size_t>(off);

        if (is_replace) {
            // REPLACE (spec Brother): 1 byte de valor seguido, repetido cnt
            // vezes a partir de pos.
            if (cur >= end) {
                throw std::runtime_error("Mode9 decode: REPLACE missing value");
            }
            const std::uint8_t lit = *cur++;
            if (pos + static_cast<std::size_t>(cnt) > out.size()) {
                out.resize(pos + static_cast<std::size_t>(cnt), 0);
            }
            for (int j = 0; j < cnt; ++j) {
                out[pos + static_cast<std::size_t>(j)] = lit;
            }
            pos += static_cast<std::size_t>(cnt);
        } else {
            // INSERT (spec Brother): cnt bytes literais consecutivos.
            if (static_cast<std::size_t>(cnt) > static_cast<std::size_t>(end - cur)) {
                throw std::runtime_error("Mode9 decode: INSERT truncated data");
            }
            if (pos + static_cast<std::size_t>(cnt) > out.size()) {
                out.resize(pos + static_cast<std::size_t>(cnt), 0);
            }
            for (int j = 0; j < cnt; ++j) {
                out[pos + static_cast<std::size_t>(j)] = *cur++;
            }
            pos += static_cast<std::size_t>(cnt);
        }
    }

    return out;
}
