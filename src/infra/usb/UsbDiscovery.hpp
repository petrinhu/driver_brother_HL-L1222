#ifndef USB_DISCOVERY_HPP
#define USB_DISCOVERY_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Discovery tipado de impressoras Brother em /sys/bus/usb. Itera
// devices, filtra por VID 0x04F9 (Brother), retorna metadados +
// caminho /dev/usb/lpN inferido via sysfs.
//
// Sem dependência de libusb. Standalone, leitura sysfs only — usuário
// não precisa privilégios de USB raw para enumerar.
struct UsbPrinterDevice {
    std::uint16_t vid = 0;        // 0x04F9 para Brother
    std::uint16_t pid = 0;        // 0x0738 para HL-L1222
    std::string product;           // "HL-L1222"
    std::string serial;            // ex.: "U67645H4L127295"
    std::string sysfs_path;        // ex.: "/sys/bus/usb/devices/3-1"
    std::string device_node;       // ex.: "/dev/usb/lp0" se usblp
                                    // criou char device, else vazio
};

class UsbDiscovery {
public:
    // Brother USB Vendor ID conhecido (vide
    // docs/research/protocol_brother_full.md).
    static constexpr std::uint16_t BROTHER_VID = 0x04F9;

    // Lista todos os Brother USB. Se nenhum, retorna vector vazio.
    [[nodiscard]] static std::vector<UsbPrinterDevice>
    list_brother(const std::string& sysfs_root = "/sys/bus/usb/devices");

    // Conveniência: pega o primeiro Brother encontrado, com /dev/usb/lpN
    // não-vazio. Útil para daemon escolher device default.
    [[nodiscard]] static std::optional<UsbPrinterDevice>
    first_brother_with_node(
        const std::string& sysfs_root = "/sys/bus/usb/devices");
};

#endif  // USB_DISCOVERY_HPP
