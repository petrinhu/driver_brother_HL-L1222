#include "PrintDaemon.hpp"
#include "../infra/cups/CupsGateway.hpp"
#include <exception>
#include <iostream>
#include <string>
#include <utility>

PrintDaemon::PrintDaemon(std::unique_ptr<IPrinterEncoder> encoder,
                         std::unique_ptr<ITelemetry> telemetry,
                         std::unique_ptr<ILogger> logger)
    : encoder_(std::move(encoder)),
      telemetry_(std::move(telemetry)),
      logger_(std::move(logger)),
      gateway_(std::make_unique<CupsGateway>()) {
    telemetry_->start();
}

PrintDaemon::PrintDaemon(std::unique_ptr<IPrinterEncoder> encoder,
                         std::unique_ptr<ITelemetry> telemetry,
                         std::unique_ptr<ILogger> logger,
                         std::unique_ptr<CupsGateway> gateway)
    : encoder_(std::move(encoder)),
      telemetry_(std::move(telemetry)),
      logger_(std::move(logger)),
      gateway_(std::move(gateway)) {
    telemetry_->start();
}

PrintDaemon::~PrintDaemon() = default;

void PrintDaemon::run() {
    constexpr size_t CHUNK_SIZE = 4096;

    auto write_bytes = [](const std::vector<uint8_t>& bytes) {
        if (!bytes.empty()) {
            std::cout.write(reinterpret_cast<const char*>(bytes.data()),
                            static_cast<std::streamsize>(bytes.size()));
        }
    };

    try {
        telemetry_->broadcast("Daemon started");
        write_bytes(encoder_->begin_stream());
        while (true) {
            auto chunk = gateway_->read_next_chunk(CHUNK_SIZE);
            if (chunk.empty()) {
                break;
            }
            write_bytes(encoder_->process_chunk(chunk));
        }
        write_bytes(encoder_->end_stream());
        std::cout.flush();
        if (logger_) {
            logger_->info("Job processed successfully via streaming");
        }
        telemetry_->broadcast("Job finished");
    } catch (const std::exception& e) {
        if (logger_) {
            logger_->error(std::string("daemon exception: ") + e.what());
        }
        telemetry_->broadcast("Job failed");
    } catch (...) {
        if (logger_) {
            logger_->error("daemon unknown exception (non-std::exception)");
        }
        telemetry_->broadcast("Job failed");
    }
}
