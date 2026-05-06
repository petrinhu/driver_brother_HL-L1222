// brhll1222-admin: CLI para enviar pacotes BRCUSTOMMODE/BRCM0001 à
// impressora Brother HL-L1222 (E12.2.1).
//
// Subcomandos:
//   read <key>                         - lê configuração via BRCM Read
//   write <key> <value>                - escreve config via BRCM Write
//   reboot {soft|hard}                 - reboot via BRCM Write reboot=1
//   status                             - imprime status PJL atual
//
// Flags globais:
//   --device /dev/usb/lpN              - override discovery
//   --persist                          - usa @PJL DEFAULT (nvram)
//   --timeout SECS                     - timeout backchannel (default 5)
//
// Exemplos:
//   brhll1222-admin status
//   brhll1222-admin read AUTOSLEEP
//   brhll1222-admin write AUTOSLEEP 5
//   brhll1222-admin --persist write AUTOSLEEP 5
//   brhll1222-admin reboot soft

#include "domain/entities/JobConfig.hpp"
#include "domain/entities/PrinterStatus.hpp"
#include "infra/brcustom/BrcmPackage.hpp"
#include "infra/encoders/BrotherAdminJob.hpp"
#include "infra/usb/BackchannelReader.hpp"
#include "infra/usb/BrotherPrinterStatus.hpp"
#include "infra/usb/UsbDiscovery.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <unistd.h>
#include <vector>

namespace {

struct Args {
    std::string device;
    bool persist = false;
    std::chrono::seconds timeout{5};
    std::string subcommand;
    std::vector<std::string> positional;
};

void print_usage() {
    std::cout <<
"Usage: brhll1222-admin [--device /dev/usb/lpN] [--persist] [--timeout SECS]\n"
"                       <subcommand> [args]\n\n"
"Subcommands:\n"
"  status                       Print current PJL status (CODE/DISPLAY/ONLINE).\n"
"  read <key>                   Read BRCM key.\n"
"  write <key> <value>          Write BRCM key.\n"
"  reboot {soft|hard}           Reboot printer via BRCM.\n"
"  setsleep <seconds>           Set AUTOSLEEP via @PJL DEFAULT/SET.\n"
"  identity                     Print model/serial/firmware identity.\n";
}

bool parse_args(int argc, char* argv[], Args& a) {
    int i = 1;
    while (i < argc) {
        const std::string s = argv[i];
        if (s == "--device" && i + 1 < argc) {
            a.device = argv[++i];
        } else if (s == "--persist") {
            a.persist = true;
        } else if (s == "--timeout" && i + 1 < argc) {
            try { a.timeout = std::chrono::seconds(std::stoi(argv[++i])); }
            catch (...) { return false; }
        } else if (s == "-h" || s == "--help") {
            print_usage();
            std::exit(0);
        } else if (a.subcommand.empty()) {
            a.subcommand = s;
        } else {
            a.positional.push_back(s);
        }
        ++i;
    }
    return !a.subcommand.empty();
}

std::string resolve_device(const std::string& override_path) {
    if (!override_path.empty()) return override_path;
    auto found = UsbDiscovery::first_brother_with_node();
    if (found) return found->device_node;
    return "/dev/usb/lp0";
}

bool write_bytes(const std::string& device, const std::vector<std::uint8_t>& bytes) {
    int fd = ::open(device.c_str(), O_WRONLY);
    if (fd < 0) {
        std::fprintf(stderr, "ERRO: open(%s) falhou: %s\n",
                     device.c_str(), std::strerror(errno));
        return false;
    }
    const auto n = ::write(fd, bytes.data(), bytes.size());
    ::close(fd);
    if (n != static_cast<ssize_t>(bytes.size())) {
        std::fprintf(stderr, "ERRO: write parcial: %zd/%zu\n", n, bytes.size());
        return false;
    }
    return true;
}

int cmd_status(const Args& a) {
    BackchannelReader reader(resolve_device(a.device));
    if (!reader.is_open()) {
        std::fprintf(stderr, "ERRO: backchannel não disponível em %s\n",
                     resolve_device(a.device).c_str());
        return 1;
    }
    BrotherPrinterStatus status(reader, a.timeout);
    auto info = status.printer_status();
    std::cout << "code: " << info.code << "\n"
              << "display: [" << info.display << "]\n"
              << "online: " << (info.online ? "yes" : "no") << "\n";
    if (info.page_count) std::cout << "page_count: " << *info.page_count << "\n";
    return 0;
}

int cmd_identity(const Args& a) {
    BackchannelReader reader(resolve_device(a.device));
    if (!reader.is_open()) {
        std::fprintf(stderr, "ERRO: backchannel indisponível\n");
        return 1;
    }
    BrotherPrinterStatus status(reader, a.timeout);
    auto id = status.printer_identity();
    if (id.model)        std::cout << "model: " << *id.model << "\n";
    if (id.serial)       std::cout << "serial: " << *id.serial << "\n";
    if (id.firmware_id)  std::cout << "firmware_id: " << *id.firmware_id << "\n";
    if (id.firmware_ver) std::cout << "firmware_ver: " << *id.firmware_ver << "\n";
    if (id.model_code)   std::cout << "model_code: " << *id.model_code << "\n";
    return 0;
}

int cmd_read(const Args& a) {
    if (a.positional.empty()) {
        std::fprintf(stderr, "ERRO: read requer <key>\n");
        return 2;
    }
    BrcmPackage pkg;
    pkg.header.command = BrcmCommand::Read;
    pkg.data.assign(a.positional[0].begin(), a.positional[0].end());
    auto bytes = BrcmPackageEncoder::encode(pkg);
    if (!write_bytes(resolve_device(a.device), bytes)) return 3;
    std::cout << "BRCM Read sent: " << a.positional[0] << "\n";
    return 0;
}

int cmd_write(const Args& a) {
    if (a.positional.size() < 2) {
        std::fprintf(stderr, "ERRO: write requer <key> <value>\n");
        return 2;
    }
    BrcmPackage pkg;
    pkg.header.command = BrcmCommand::Write;
    const std::string body = a.positional[0] + "=" + a.positional[1];
    pkg.data.assign(body.begin(), body.end());
    auto bytes = BrcmPackageEncoder::encode(pkg);
    if (!write_bytes(resolve_device(a.device), bytes)) return 3;
    std::cout << "BRCM Write sent: " << body << "\n";
    return 0;
}

int cmd_reboot(const Args& a) {
    if (a.positional.empty()) {
        std::fprintf(stderr, "ERRO: reboot requer {soft|hard}\n");
        return 2;
    }
    BrcmPackage pkg;
    pkg.header.command = BrcmCommand::Write;
    pkg.header.reboot = true;
    const std::string body = "REBOOT_TYPE=" + a.positional[0];
    pkg.data.assign(body.begin(), body.end());
    auto bytes = BrcmPackageEncoder::encode(pkg);
    if (!write_bytes(resolve_device(a.device), bytes)) return 3;
    std::cout << "BRCM Reboot (" << a.positional[0] << ") sent\n";
    return 0;
}

int cmd_setsleep(const Args& a) {
    if (a.positional.empty()) {
        std::fprintf(stderr, "ERRO: setsleep requer <segundos>\n");
        return 2;
    }
    JobConfig cfg;
    try {
        cfg.auto_sleep = static_cast<std::uint32_t>(std::stoul(a.positional[0]));
    } catch (...) {
        std::fprintf(stderr, "ERRO: setsleep argumento inválido\n");
        return 2;
    }
    BrotherAdminJob job(cfg, a.persist);
    auto bytes = job.serialize();
    if (!write_bytes(resolve_device(a.device), bytes)) return 3;
    std::cout << "AUTOSLEEP " << *cfg.auto_sleep
              << " (" << (a.persist ? "DEFAULT/nvram" : "SET/job-only") << ") sent\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    Args a;
    if (!parse_args(argc, argv, a)) {
        print_usage();
        return 1;
    }
    if (a.subcommand == "status") return cmd_status(a);
    if (a.subcommand == "identity") return cmd_identity(a);
    if (a.subcommand == "read") return cmd_read(a);
    if (a.subcommand == "write") return cmd_write(a);
    if (a.subcommand == "reboot") return cmd_reboot(a);
    if (a.subcommand == "setsleep") return cmd_setsleep(a);

    std::fprintf(stderr, "ERRO: subcomando '%s' desconhecido\n",
                 a.subcommand.c_str());
    print_usage();
    return 1;
}
