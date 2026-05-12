#ifndef HTTP_TO_USB_BRIDGE_HPP
#define HTTP_TO_USB_BRIDGE_HPP

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// HTTP-USB Bridge: gateway REST minimalista que expõe a impressora
// `brhll1222` via HTTP. Endpoints suportados:
//
//   POST /print          envia raw bytes do body para o pipeline CUPS
//                         (lp -d brhll1222 stdin equivalente). Responde
//                         200 OK + job-id JSON.
//   GET  /status         retorna JSON com status atual (placeholder até
//                         conectar com IPrinterStatus real).
//   GET  /health         retorna 200 "ok" — health check trivial.
//
// Implementação: raw socket TCP sem dependências externas. HTTP/1.1
// parser inline (request line + headers + body). Compatível com curl
// padrão. Inspirado em `HttpToUsbBridge.exe` do iPrint&Scan Brother
// (estrutura aprendida via análise estática, código reimplementado).
//
// Uso:
//   HttpToUsbBridge bridge(9100);
//   bridge.set_print_handler([](const std::vector<std::uint8_t>& payload)
//                            -> std::string {
//       return "{\"job\": \"123\"}";  // ou JSON real
//   });
//   bridge.run_forever();   // block até stop()
//
// Não usa threads pesadas: aceita 1 conexão por vez (sufficient para
// printer queue, evita concorrência indevida com pipeline CUPS).
class HttpToUsbBridge {
public:
    using PrintHandler =
        std::function<std::string(const std::vector<std::uint8_t>&)>;
    using StatusHandler = std::function<std::string()>;

    // bind_addr default = "127.0.0.1" (localhost-only para segurança).
    // Use "0.0.0.0" para aceitar conexões externas (apenas em ambientes
    // controlados).
    explicit HttpToUsbBridge(std::uint16_t port,
                             std::string bind_addr = "127.0.0.1");
    ~HttpToUsbBridge();

    HttpToUsbBridge(const HttpToUsbBridge&) = delete;
    HttpToUsbBridge& operator=(const HttpToUsbBridge&) = delete;
    HttpToUsbBridge(HttpToUsbBridge&&) = delete;
    HttpToUsbBridge& operator=(HttpToUsbBridge&&) = delete;

    void set_print_handler(PrintHandler h);
    void set_status_handler(StatusHandler h);

    // Inicia o listening socket. Retorna false se bind falhar.
    [[nodiscard]] bool start();

    // Bloqueia processando requests até stop() ser chamado por outra
    // thread ou um sinal de erro fatal.
    void run_forever();

    // Processa N requests e retorna. Útil para tests.
    [[nodiscard]] int run_once(int max_requests = 1);

    // Sinaliza para sair de run_forever() na próxima iteração.
    void stop();

    // Returns true once start() succeeded + socket is listening.
    [[nodiscard]] bool is_running() const noexcept { return running_; }

    // Port real (útil para tests onde port=0 = bind aleatório).
    [[nodiscard]] std::uint16_t bound_port() const noexcept { return port_; }

private:
    std::uint16_t port_;
    std::string bind_addr_;
    int server_fd_ = -1;
    std::atomic<bool> running_{false};
    std::atomic<bool> stop_requested_{false};
    PrintHandler print_handler_;
    StatusHandler status_handler_;

    [[nodiscard]] bool handle_client(int client_fd);
};

#endif  // HTTP_TO_USB_BRIDGE_HPP
