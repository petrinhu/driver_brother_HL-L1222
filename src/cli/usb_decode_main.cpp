// usb-decode: decoda pcap usbmon Linux em pares request/response binários.
// Substitui scripts/usb-decode.py (E17.1.2 reescrito em C++20).
//
// Pcap usbmon (DLT 189 e 220) tem cada frame com:
//   global header 24 B + record (16 B ts/incl/orig + payload).
//   Payload: 64 B URB header + data.
//
// URB header layout (offsets):
//   +0  id (u64)
//   +8  urb_type (char)        'S'=submit, 'C'=callback, 'E'=error
//   +9  transfer_type (u8)     0=isoc, 1=intr, 2=ctrl, 3=bulk
//   +10 endpoint (u8)          bit 7 = 1 IN, 0 OUT
//   +11 device_address
//   +12 bus_id (u16)
//   +36 data_length (u32)
//   +64 payload bytes (data_length)
//
// Uso:
//   usb-decode CAPTURE.pcap OUT_DIR/

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace fs = std::filesystem;

namespace {

constexpr std::size_t USBMON_HEADER_LEN = 64;
constexpr std::uint8_t TRANSFER_TYPE_BULK = 3;

template <typename T>
T read_le(const std::uint8_t* p) {
    T v = 0;
    std::memcpy(&v, p, sizeof(T));
    return v;
}

template <typename T>
T read_be(const std::uint8_t* p) {
    T v = 0;
    for (std::size_t i = 0; i < sizeof(T); ++i) {
        v = (v << 8) | p[i];
    }
    return v;
}

struct PcapHeader {
    bool ok = false;
    bool little_endian = true;
    std::uint32_t network = 0;
};

PcapHeader read_pcap_global(std::ifstream& fh) {
    PcapHeader h;
    std::uint8_t buf[24];
    if (!fh.read(reinterpret_cast<char*>(buf), 24)) return h;
    // pcap magic: file bytes literais.
    //   \xd4\xc3\xb2\xa1  = LE pcap
    //   \xa1\xb2\xc3\xd4  = BE pcap
    if (buf[0] == 0xD4 && buf[1] == 0xC3 && buf[2] == 0xB2 && buf[3] == 0xA1) {
        h.little_endian = true;
    } else if (buf[0] == 0xA1 && buf[1] == 0xB2 && buf[2] == 0xC3 && buf[3] == 0xD4) {
        h.little_endian = false;
    } else {
        return h;
    }
    h.network = h.little_endian ? read_le<std::uint32_t>(buf + 20)
                                 : read_be<std::uint32_t>(buf + 20);
    if (h.network != 189 && h.network != 220) return h;
    h.ok = true;
    return h;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::fprintf(stderr, "Usage: %s CAPTURE.pcap OUT_DIR/\n", argv[0]);
        return 1;
    }
    const fs::path pcap_path = argv[1];
    const fs::path out_dir = argv[2];

    std::error_code ec;
    fs::create_directories(out_dir, ec);

    std::ifstream fh(pcap_path, std::ios::binary);
    if (!fh) {
        std::fprintf(stderr, "ERRO: open %s\n", pcap_path.c_str());
        return 1;
    }

    auto hdr = read_pcap_global(fh);
    if (!hdr.ok) {
        std::fprintf(stderr, "ERRO: pcap inválido ou link-type não usbmon\n");
        return 1;
    }

    int out_idx = 0;
    int in_idx = 0;
    int written = 0;
    int seq = 0;
    double t0 = -1.0;

    std::ofstream manifest(out_dir / "manifest.txt");
    manifest << "# pcap: " << pcap_path.string() << "\n";

    while (fh) {
        std::uint8_t rec[16];
        if (!fh.read(reinterpret_cast<char*>(rec), 16)) break;

        const auto get_u32 = [&](std::size_t off) {
            return hdr.little_endian ? read_le<std::uint32_t>(rec + off)
                                      : read_be<std::uint32_t>(rec + off);
        };
        const std::uint32_t ts_sec = get_u32(0);
        const std::uint32_t ts_us = get_u32(4);
        const std::uint32_t incl = get_u32(8);
        // skip orig_len at offset 12

        std::vector<std::uint8_t> payload(incl);
        if (incl == 0 || !fh.read(reinterpret_cast<char*>(payload.data()),
                                    static_cast<std::streamsize>(incl))) {
            break;
        }
        if (incl < USBMON_HEADER_LEN) continue;

        ++seq;
        const char urb_type = static_cast<char>(payload[8]);
        const std::uint8_t xfer = payload[9];
        const std::uint8_t ep_byte = payload[10];
        const std::uint8_t device = payload[11];
        const std::uint16_t bus = hdr.little_endian
            ? read_le<std::uint16_t>(payload.data() + 12)
            : read_be<std::uint16_t>(payload.data() + 12);
        const std::uint32_t data_len = hdr.little_endian
            ? read_le<std::uint32_t>(payload.data() + 36)
            : read_be<std::uint32_t>(payload.data() + 36);

        if (xfer != TRANSFER_TYPE_BULK) continue;
        if (data_len == 0) continue;
        if (USBMON_HEADER_LEN + data_len > payload.size()) continue;

        const bool is_in = (ep_byte & 0x80) != 0;
        // OUT: data no submit 'S'; IN: data no callback 'C'.
        if (!is_in && urb_type != 'S') continue;
        if (is_in && urb_type != 'C') continue;

        const double ts = ts_sec + ts_us / 1e6;
        if (t0 < 0) t0 = ts;
        const double rel = ts - t0;

        char fname[32];
        if (is_in) {
            ++in_idx;
            std::snprintf(fname, sizeof(fname), "%04d_IN.bin", in_idx);
        } else {
            ++out_idx;
            std::snprintf(fname, sizeof(fname), "%04d_OUT.bin", out_idx);
        }

        std::ofstream out(out_dir / fname, std::ios::binary);
        out.write(reinterpret_cast<const char*>(payload.data() + USBMON_HEADER_LEN),
                  static_cast<std::streamsize>(data_len));
        out.close();

        char line[256];
        std::snprintf(line, sizeof(line),
                      "%06d  t+%8.4fs  %3s EP%02X bus=%u dev=%u  %6uB  -> %s\n",
                      seq, rel, is_in ? "IN" : "OUT", ep_byte & 0x7F,
                      bus, device, data_len, fname);
        manifest << line;
        ++written;
    }

    manifest.close();

    // Reescreve manifest com header info no topo.
    std::ifstream mf_in(out_dir / "manifest.txt");
    std::string body((std::istreambuf_iterator<char>(mf_in)), {});
    mf_in.close();
    std::ofstream mf_out(out_dir / "manifest.txt", std::ios::trunc);
    mf_out << "# pcap: " << pcap_path.string() << "\n"
           << "# total bulk packets escritos: " << written << "\n"
           << "# OUT: " << out_idx << ", IN: " << in_idx << "\n"
           << body;
    mf_out.close();

    std::printf("OK: %d pacotes (%d OUT, %d IN) -> %s\n",
                written, out_idx, in_idx, out_dir.c_str());
    std::printf("Manifest: %s/manifest.txt\n", out_dir.c_str());
    return 0;
}
