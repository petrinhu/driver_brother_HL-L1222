#include "PrintDaemon.hpp"
#include "../infra/cups/CupsGateway.hpp"
#include "../infra/debug/AuditLogger.hpp"
#include "../infra/telemetry/TelemetryServer.hpp"
#include "../domain/entities/PrintJob.hpp"
#include <iostream>

PrintDaemon::PrintDaemon(std::unique_ptr<IPrinterEncoder> encoder) 
    : encoder_(std::move(encoder)), telemetry_("/tmp/brhll1222.sock") {
    telemetry_.start();
}

void PrintDaemon::run() {
    CupsGateway gateway;
    const size_t CHUNK_SIZE = 4096;
    
    try {
        telemetry_.broadcast("Daemon started");
        while (true) {
            auto chunk = gateway.read_next_chunk(CHUNK_SIZE);
            if (chunk.empty()) break;
            
            auto encoded_chunk = encoder_->process_chunk(chunk);
            if (!encoded_chunk.empty()) {
                std::cout.write(reinterpret_cast<const char*>(encoded_chunk.data()), encoded_chunk.size());
            }
        }
        AuditLogger::log("saude.json", "Job processed successfully via streaming");
        telemetry_.broadcast("Job finished");
    } catch (...) {
        AuditLogger::log("errors.json", "Failed to process job");
        telemetry_.broadcast("Job failed");
    }
}
