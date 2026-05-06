#include "PjlResponseParser.hpp"

#include <algorithm>
#include <cctype>

namespace {

// trim left/right whitespace (excluindo \r\n).
std::string_view trim(std::string_view s) {
    auto is_space = [](char c) {
        return c == ' ' || c == '\t';
    };
    std::size_t b = 0;
    while (b < s.size() && is_space(s[b])) ++b;
    std::size_t e = s.size();
    while (e > b && is_space(s[e - 1])) --e;
    return s.substr(b, e - b);
}

std::string strip_quotes(std::string_view v) {
    if (v.size() >= 2 && v.front() == '"' && v.back() == '"') {
        return std::string(v.substr(1, v.size() - 2));
    }
    return std::string(v);
}

// Tokeniza uma linha numa response em (key, value) por '='.
bool parse_kv(std::string_view line, std::string& key, std::string& value) {
    const auto eq = line.find('=');
    if (eq == std::string_view::npos) return false;
    key = std::string(trim(line.substr(0, eq)));
    value = strip_quotes(trim(line.substr(eq + 1)));
    return !key.empty();
}

// Lê próxima linha do buffer a partir de pos. Retorna view da linha
// (sem terminadores) e atualiza pos para o início da próxima.
std::string_view next_line(std::string_view buf, std::size_t& pos) {
    if (pos >= buf.size()) return {};
    const auto start = pos;
    while (pos < buf.size() && buf[pos] != '\n' && buf[pos] != '\f') {
        ++pos;
    }
    auto line = buf.substr(start, pos - start);
    if (pos < buf.size()) {
        if (buf[pos] == '\f') {
            // form feed = boundary; consumimos.
            ++pos;
        } else {
            // '\n', consume.
            ++pos;
        }
    }
    // Tira CR final.
    if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }
    return line;
}

}  // namespace

std::vector<PjlResponse>
PjlResponseParser::parse(std::string_view buffer) {
    std::vector<PjlResponse> out;
    std::size_t pos = 0;

    while (pos < buffer.size()) {
        // Pula whitespace + linhas vazias entre responses.
        while (pos < buffer.size()
               && (buffer[pos] == '\n' || buffer[pos] == '\r'
                   || buffer[pos] == '\f' || buffer[pos] == ' '
                   || buffer[pos] == '\t')) {
            ++pos;
        }
        if (pos >= buffer.size()) break;

        // Próxima linha deve começar com "@PJL ".
        auto first = next_line(buffer, pos);
        if (first.empty()) break;
        if (first.size() < 5 || first.substr(0, 5) != "@PJL ") {
            // Stray line (não inicia response). Ignora.
            continue;
        }

        PjlResponse r;
        // Após "@PJL ", até próximo whitespace = command (1 token); resto
        // é args. Brother usa "INFO STATUS", "DINQUIRE BRMODELCODE", etc.
        // Heurística: se primeiro token == INFO/DINQUIRE/USTATUS, segundo
        // token também faz parte do command. Caso contrário, command =
        // primeiro token, args = resto.
        auto rest = first.substr(5);
        const std::size_t sp1 = rest.find(' ');
        if (sp1 == std::string_view::npos) {
            r.command = std::string(rest);
        } else {
            const std::string first_tok(rest.substr(0, sp1));
            if (first_tok == "INFO" || first_tok == "DINQUIRE"
                || first_tok == "INQUIRE" || first_tok == "USTATUS") {
                const std::size_t sp2 = rest.find(' ', sp1 + 1);
                if (sp2 == std::string_view::npos) {
                    r.command = std::string(rest);
                } else {
                    r.command = std::string(rest.substr(0, sp2));
                    r.args = std::string(trim(rest.substr(sp2 + 1)));
                }
            } else {
                r.command = first_tok;
                r.args = std::string(trim(rest.substr(sp1 + 1)));
            }
        }

        // Coleta linhas seguintes até linha vazia ou próximo "@PJL".
        while (pos < buffer.size()) {
            // Se próxima linha começa com @PJL (peek), termina response.
            std::size_t peek = pos;
            auto line = next_line(buffer, peek);
            if (line.empty()) {
                pos = peek;
                break;
            }
            if (line.size() >= 5 && line.substr(0, 5) == "@PJL ") {
                // Não consumir; deixa para próxima iteração.
                break;
            }
            pos = peek;
            std::string key;
            std::string value;
            if (parse_kv(line, key, value)) {
                r.fields[key] = value;
            }
        }
        out.push_back(std::move(r));
    }
    return out;
}
