#include "UsbDiscovery.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace {

std::string read_trimmed(const fs::path& p) {
    std::ifstream f(p);
    if (!f) return "";
    std::string s;
    std::getline(f, s);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) {
        s.pop_back();
    }
    return s;
}

std::optional<std::uint16_t> read_hex16(const fs::path& p) {
    const std::string s = read_trimmed(p);
    if (s.empty()) return std::nullopt;
    try {
        return static_cast<std::uint16_t>(std::stoul(s, nullptr, 16));
    } catch (...) {
        return std::nullopt;
    }
}

// Procura /dev/usb/lpN associado a este device USB. Heurística: percorre
// subdirs do sysfs_path e busca por "usbmisc/lpN" ou "lp0..lp9" como
// nome de char device.
std::string find_lp_node(const fs::path& sysfs_path) {
    std::error_code ec;
    if (!fs::is_directory(sysfs_path, ec)) return "";

    // Procura recursivamente por subdir contendo "usbmisc/lpN".
    for (const auto& sub : fs::recursive_directory_iterator(
             sysfs_path,
             fs::directory_options::skip_permission_denied,
             ec)) {
        if (ec) break;
        if (!sub.is_directory(ec)) continue;
        const auto& name = sub.path().filename().string();
        if (name.rfind("lp", 0) == 0 && name.size() > 2 && std::isdigit(name[2])) {
            return "/dev/usb/" + name;
        }
    }
    return "";
}

}  // namespace

std::vector<UsbPrinterDevice>
UsbDiscovery::list_brother(const std::string& sysfs_root) {
    std::vector<UsbPrinterDevice> out;
    std::error_code ec;
    if (!fs::is_directory(sysfs_root, ec)) {
        return out;
    }

    for (const auto& entry : fs::directory_iterator(sysfs_root, ec)) {
        if (ec) break;
        if (!entry.is_symlink() && !entry.is_directory(ec)) continue;

        const auto vid_path = entry.path() / "idVendor";
        if (!fs::exists(vid_path, ec)) continue;

        const auto vid = read_hex16(vid_path);
        if (!vid || *vid != BROTHER_VID) continue;

        UsbPrinterDevice dev;
        dev.vid = *vid;
        dev.pid = read_hex16(entry.path() / "idProduct").value_or(0);
        dev.product = read_trimmed(entry.path() / "product");
        dev.serial  = read_trimmed(entry.path() / "serial");
        dev.sysfs_path = entry.path().string();
        dev.device_node = find_lp_node(entry.path());
        out.push_back(std::move(dev));
    }
    return out;
}

std::optional<UsbPrinterDevice>
UsbDiscovery::first_brother_with_node(const std::string& sysfs_root) {
    auto devs = list_brother(sysfs_root);
    for (auto& d : devs) {
        if (!d.device_node.empty()) return d;
    }
    return std::nullopt;
}
