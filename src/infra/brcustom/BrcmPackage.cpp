#include "BrcmPackage.hpp"

#include <algorithm>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace {

constexpr const char* UEL = "\x1B%-12345X";

const char* command_str(BrcmCommand c) {
    switch (c) {
        case BrcmCommand::Read:  return "R";
        case BrcmCommand::Write: return "W";
        case BrcmCommand::Ack:   return "A";
    }
    return "?";
}

std::string serialize_header(const BrcmHeader& h) {
    std::ostringstream oss;
    oss << "begin_header{"
        << "command=" << command_str(h.command)
        << ",reboot=" << (h.reboot ? "1" : "0")
        << ",size=" << h.size
        << ",archive=" << (h.archive ? "T" : "F")
        << ",encrypt=" << (h.encrypt ? "T" : "F");
    if (h.command == BrcmCommand::Ack) {
        oss << ",errorcode=" << static_cast<int>(h.error_code);
    }
    oss << "}end_header";
    return oss.str();
}

}  // namespace

std::vector<std::uint8_t>
BrcmPackageEncoder::encode(const BrcmPackage& pkg) {
    std::string head;
    head += UEL;
    head += "@PJL\r\n";
    head += "@PJL ENTER LANGUAGE=BRCUSTOMMODE\r\n";
    head += "BRCM0001\r\n";

    BrcmHeader hdr_with_size = pkg.header;
    hdr_with_size.size = static_cast<std::uint32_t>(pkg.data.size());
    head += serialize_header(hdr_with_size);
    head += "\r\nbegin_data{";

    std::vector<std::uint8_t> out(head.begin(), head.end());
    out.insert(out.end(), pkg.data.begin(), pkg.data.end());
    const std::string tail = std::string("}end_data") + UEL;
    out.insert(out.end(), tail.begin(), tail.end());
    return out;
}

namespace {

std::size_t find_seq(const std::vector<std::uint8_t>& haystack,
                     const std::string& needle, std::size_t from = 0) {
    if (from >= haystack.size()) return std::string::npos;
    auto it = std::search(haystack.begin() + static_cast<std::ptrdiff_t>(from),
                          haystack.end(), needle.begin(), needle.end());
    if (it == haystack.end()) return std::string::npos;
    return static_cast<std::size_t>(std::distance(haystack.begin(), it));
}

std::string slice(const std::vector<std::uint8_t>& bytes,
                  std::size_t start, std::size_t end) {
    if (end <= start || end > bytes.size()) return "";
    return std::string(bytes.begin() + static_cast<std::ptrdiff_t>(start),
                       bytes.begin() + static_cast<std::ptrdiff_t>(end));
}

void parse_header_fields(const std::string& body, BrcmHeader& h) {
    std::stringstream ss(body);
    std::string token;
    while (std::getline(ss, token, ',')) {
        const auto eq = token.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = token.substr(0, eq);
        const std::string val = token.substr(eq + 1);
        if (key == "command") {
            if (!val.empty()) {
                switch (val[0]) {
                    case 'R': h.command = BrcmCommand::Read;  break;
                    case 'W': h.command = BrcmCommand::Write; break;
                    case 'A': h.command = BrcmCommand::Ack;   break;
                    default: break;
                }
            }
        } else if (key == "reboot") {
            h.reboot = (val == "1" || val == "T" || val == "TRUE");
        } else if (key == "size") {
            try { h.size = static_cast<std::uint32_t>(std::stoul(val)); }
            catch (...) { /* mantém 0 */ }
        } else if (key == "archive") {
            h.archive = (val == "T" || val == "1" || val == "TRUE");
        } else if (key == "encrypt") {
            h.encrypt = (val == "T" || val == "1" || val == "TRUE");
        } else if (key == "errorcode") {
            try {
                int n = std::stoi(val);
                if (n >= 0 && n <= 12) {
                    h.error_code = static_cast<BrcmErrorCode>(n);
                }
            } catch (...) { /* mantém None */ }
        }
    }
}

}  // namespace

BrcmPackage BrcmPackageDecoder::decode(const std::vector<std::uint8_t>& bytes) {
    const auto bh = find_seq(bytes, "begin_header{");
    if (bh == std::string::npos) {
        throw std::runtime_error("BRCM decode: missing begin_header");
    }
    const auto eh = find_seq(bytes, "}end_header", bh);
    if (eh == std::string::npos) {
        throw std::runtime_error("BRCM decode: missing end_header");
    }
    const auto bd = find_seq(bytes, "begin_data{", eh);
    if (bd == std::string::npos) {
        throw std::runtime_error("BRCM decode: missing begin_data");
    }
    const auto ed = find_seq(bytes, "}end_data", bd);
    if (ed == std::string::npos) {
        throw std::runtime_error("BRCM decode: missing end_data");
    }

    BrcmPackage pkg;
    const std::string header_body =
        slice(bytes, bh + std::string("begin_header{").size(), eh);
    parse_header_fields(header_body, pkg.header);

    const auto data_start = bd + std::string("begin_data{").size();
    pkg.data.assign(bytes.begin() + static_cast<std::ptrdiff_t>(data_start),
                    bytes.begin() + static_cast<std::ptrdiff_t>(ed));
    return pkg;
}
