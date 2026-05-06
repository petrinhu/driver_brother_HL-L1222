#ifndef PJL_RESPONSE_PARSER_HPP
#define PJL_RESPONSE_PARSER_HPP

#include "../../domain/entities/PjlResponse.hpp"

#include <string_view>
#include <vector>

// Parser stateless para buffers de respostas PJL backchannel.
//
// Comportamento:
//   - Aceita buffer com 1+ responses concatenadas (Brother emite \f =
//     0x0C entre responses na mesma queue).
//   - Cada response começa com "@PJL <command> [args]\r\n", seguida de
//     N linhas "KEY=VALUE" ou 'KEY="VALUE"'.
//   - Linha vazia ou \f termina a response atual.
//   - Tolera \r\n e \n; ignora espaços extra em volta de "=".
//
// Garantias:
//   - Não joga exceção (input malformado vira PjlResponse parcial).
//   - Reentrante: stateless. Parser de fluxo (incremental) virá em
//     iteração futura via wrapper que mantém prefix buffer.
class PjlResponseParser {
public:
    [[nodiscard]] static std::vector<PjlResponse>
    parse(std::string_view buffer);
};

#endif  // PJL_RESPONSE_PARSER_HPP
