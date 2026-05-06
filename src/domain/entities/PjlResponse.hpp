#ifndef PJL_RESPONSE_HPP
#define PJL_RESPONSE_HPP

#include <map>
#include <string>

// Resposta PJL única, como recebida via backchannel Bulk IN da impressora
// Brother HL-L1222. Resultado da decodificação byte-a-byte de buffers
// como:
//
//   @PJL INFO STATUS\r\n
//   CODE=10001\r\n
//   DISPLAY="READY           "\r\n
//   ONLINE=TRUE\r\n
//   \f                       (0x0C separador entre responses)
//
// command   = "INFO STATUS" (ou "INFO ID", "INFO PAGECOUNT", etc.)
// args      = string após o command na primeira linha (vazio para INFO).
// fields    = par chave/valor das linhas seguintes. Aspas em VALUE
//             removidas; espaços em trailing preservados (DISPLAY tem
//             padding fixo).
struct PjlResponse {
    std::string command;
    std::string args;
    std::map<std::string, std::string> fields;
};

#endif  // PJL_RESPONSE_HPP
