#ifndef BROTHER_ADMIN_JOB_HPP
#define BROTHER_ADMIN_JOB_HPP

#include "../../domain/entities/JobConfig.hpp"

#include <cstdint>
#include <string>
#include <vector>

// Job PJL "admin only": emite UEL + PJL header com SET/DEFAULT commands
// + EOJ + UEL, sem ENTER LANGUAGE=PCL nem raster.
//
// Uso típico (E11.3.1):
//   - Ajustar AUTOSLEEP/TIMEOUTSLEEP da impressora sem imprimir página.
//   - Ajustar ECONOMODE default da impressora.
//   - Ajustar TONERSAVEMODE / HQMMODE persistente.
//
// Diferença vs BrotherBlockEncoder:
//   - admin job NUNCA emite ENTER LANGUAGE=PCL nem *b1030m
//   - usa @PJL DEFAULT (persiste nvram) em vez de @PJL SET (apenas job)
//     quando o flag persist=true
class BrotherAdminJob {
public:
    explicit BrotherAdminJob(JobConfig config = JobConfig{},
                             bool persist = true);

    // Serializa o job admin completo em bytes prontos para escrever
    // em /dev/usb/lpN ou pipe USB.
    [[nodiscard]] std::vector<std::uint8_t> serialize() const;

    [[nodiscard]] const JobConfig& config() const noexcept { return config_; }
    [[nodiscard]] bool persist() const noexcept { return persist_; }

private:
    JobConfig config_;
    bool persist_;  // true = @PJL DEFAULT (nvram), false = @PJL SET (job-only)
};

#endif  // BROTHER_ADMIN_JOB_HPP
