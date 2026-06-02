#include "LibusbBackchannel.hpp"
#include "PjlResponseParser.hpp"

#include <dlfcn.h>

#include <algorithm>
#include <array>
#include <chrono>

namespace {

constexpr const char* UEL = "\x1B%-12345X";
constexpr unsigned char EP_OUT = 0x01;
constexpr unsigned char EP_IN = 0x82;
constexpr int IFACE = 0;

// Constantes libusb que precisamos (não temos o header; valores são ABI
// estável da libusb-1.0). Vide libusb.h: LIBUSB_SUCCESS=0,
// LIBUSB_ERROR_TIMEOUT=-7.
constexpr int LIBUSB_SUCCESS = 0;

// Ponteiros de função resolvidos via dlsym. Tipos espelham a ABI de
// libusb-1.0 (ctypes do POC /tmp/pjl_query.py).
using fn_init = int (*)(void**);
using fn_exit = void (*)(void*);
using fn_open_vid_pid = void* (*)(void*, std::uint16_t, std::uint16_t);
using fn_close = void (*)(void*);
using fn_kernel_active = int (*)(void*, int);
using fn_detach = int (*)(void*, int);
using fn_attach = int (*)(void*, int);
using fn_claim = int (*)(void*, int);
using fn_release = int (*)(void*, int);
using fn_bulk = int (*)(void*, unsigned char, unsigned char*, int, int*,
                        unsigned int);

}  // namespace

struct LibusbBackchannel::Impl {
    void* dl = nullptr;       // handle do dlopen
    void* ctx = nullptr;      // libusb_context*
    void* dev = nullptr;      // libusb_device_handle*
    bool detached = false;    // re-attach do kernel driver no close

    fn_init p_init = nullptr;
    fn_exit p_exit = nullptr;
    fn_open_vid_pid p_open = nullptr;
    fn_close p_close = nullptr;
    fn_kernel_active p_kernel_active = nullptr;
    fn_detach p_detach = nullptr;
    fn_attach p_attach = nullptr;
    fn_claim p_claim = nullptr;
    fn_release p_release = nullptr;
    fn_bulk p_bulk = nullptr;

    [[nodiscard]] bool load_symbols() {
        dl = ::dlopen("libusb-1.0.so.0", RTLD_NOW | RTLD_LOCAL);
        if (!dl) return false;
        auto sym = [this](const char* n) { return ::dlsym(dl, n); };
        p_init = reinterpret_cast<fn_init>(sym("libusb_init"));
        p_exit = reinterpret_cast<fn_exit>(sym("libusb_exit"));
        p_open = reinterpret_cast<fn_open_vid_pid>(
            sym("libusb_open_device_with_vid_pid"));
        p_close = reinterpret_cast<fn_close>(sym("libusb_close"));
        p_kernel_active = reinterpret_cast<fn_kernel_active>(
            sym("libusb_kernel_driver_active"));
        p_detach = reinterpret_cast<fn_detach>(
            sym("libusb_detach_kernel_driver"));
        p_attach = reinterpret_cast<fn_attach>(
            sym("libusb_attach_kernel_driver"));
        p_claim = reinterpret_cast<fn_claim>(sym("libusb_claim_interface"));
        p_release = reinterpret_cast<fn_release>(
            sym("libusb_release_interface"));
        p_bulk = reinterpret_cast<fn_bulk>(sym("libusb_bulk_transfer"));
        return p_init && p_exit && p_open && p_close && p_claim
               && p_release && p_bulk;
        // detach/attach/kernel_active são opcionais (nem todo backend
        // tem kernel driver); não exigimos.
    }
};

LibusbBackchannel::LibusbBackchannel(std::uint16_t vid, std::uint16_t pid)
    : impl_(new Impl()), vid_(vid), pid_(pid) {
    if (!impl_->load_symbols()) {
        return;  // libusb indisponível → fica fechado (gracioso).
    }
    if (impl_->p_init(&impl_->ctx) != LIBUSB_SUCCESS) {
        return;
    }
    impl_->dev = impl_->p_open(impl_->ctx, vid_, pid_);
    if (!impl_->dev) {
        return;  // device ausente / sem permissão → gracioso.
    }
    // Solta o kernel driver se houver (usblp). Aqui normalmente não há,
    // pois usblp está blacklisted; mas é defensivo e idempotente.
    if (impl_->p_kernel_active && impl_->p_detach
        && impl_->p_kernel_active(impl_->dev, IFACE) == 1) {
        if (impl_->p_detach(impl_->dev, IFACE) == LIBUSB_SUCCESS) {
            impl_->detached = true;
        }
    }
    if (impl_->p_claim(impl_->dev, IFACE) != LIBUSB_SUCCESS) {
        // Outro processo (ex.: backend CUPS) detém o claim. Não somos
        // donos do device; fecha gracioso.
        if (impl_->detached && impl_->p_attach) {
            (void)impl_->p_attach(impl_->dev, IFACE);
        }
        impl_->p_close(impl_->dev);
        impl_->dev = nullptr;
        return;
    }
    open_ = true;
}

LibusbBackchannel::~LibusbBackchannel() {
    if (impl_) {
        if (impl_->dev) {
            if (open_) (void)impl_->p_release(impl_->dev, IFACE);
            if (impl_->detached && impl_->p_attach) {
                (void)impl_->p_attach(impl_->dev, IFACE);
            }
            impl_->p_close(impl_->dev);
        }
        if (impl_->ctx && impl_->p_exit) impl_->p_exit(impl_->ctx);
        if (impl_->dl) ::dlclose(impl_->dl);
        delete impl_;
    }
}

bool LibusbBackchannel::send_query(std::string_view command) {
    if (!open_) return false;
    std::string payload;
    payload += UEL;
    payload += "@PJL\r\n";
    payload += "@PJL ";
    payload.append(command.data(), command.size());
    payload += "\r\n";
    payload += UEL;

    auto* buf = reinterpret_cast<unsigned char*>(payload.data());
    int total = static_cast<int>(payload.size());
    int off = 0;
    while (off < total) {
        int transferred = 0;
        const int rc = impl_->p_bulk(impl_->dev, EP_OUT, buf + off,
                                     total - off, &transferred, 3000);
        if (rc != LIBUSB_SUCCESS) return false;
        if (transferred <= 0) return false;
        off += transferred;
    }
    return true;
}

int LibusbBackchannel::read_block(int timeout_ms) {
    if (!open_) return 0;
    std::array<unsigned char, 256> buf{};
    int transferred = 0;
    const int rc = impl_->p_bulk(impl_->dev, EP_IN, buf.data(),
                                 static_cast<int>(buf.size()), &transferred,
                                 static_cast<unsigned int>(timeout_ms));
    // rc != 0 inclui LIBUSB_ERROR_TIMEOUT (-7): normal quando o back-channel
    // ainda não tem dados. Trata como "0 bytes", segue tentando.
    if (rc == LIBUSB_SUCCESS && transferred > 0) {
        raw_buf_.append(reinterpret_cast<const char*>(buf.data()),
                        static_cast<std::size_t>(transferred));
        return transferred;
    }
    return 0;
}

void LibusbBackchannel::drain() {
    if (!open_) return;
    for (int i = 0; i < 3; ++i) {
        if (read_block(200) == 0) break;
    }
    (void)flush_responses();
}

std::size_t LibusbBackchannel::poll(std::chrono::milliseconds timeout) {
    if (!open_) return 0;

    auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto remaining =
            std::chrono::duration_cast<std::chrono::milliseconds>(
                deadline - std::chrono::steady_clock::now());
        // Timeout por read curto (<=600ms) pra manter responsividade; o
        // back-channel é laggy, então iteramos até o deadline global.
        const int slot = static_cast<int>(
            std::min<std::int64_t>(600, std::max<std::int64_t>(20,
                                                               remaining.count())));
        const int n = read_block(slot);
        if (n > 0) {
            // Estende uma janela tail curta enquanto chegam bytes do mesmo
            // burst (mesma lógica do BackchannelReader::poll).
            deadline = std::min(deadline, std::chrono::steady_clock::now()
                                              + std::chrono::milliseconds(300));
        }
    }
    return flush_responses();
}

std::size_t LibusbBackchannel::flush_responses() {
    if (raw_buf_.empty()) return 0;
    auto responses = PjlResponseParser::parse(raw_buf_);
    if (callback_) {
        for (const auto& r : responses) callback_(r);
    }
    raw_buf_.clear();
    return responses.size();
}
