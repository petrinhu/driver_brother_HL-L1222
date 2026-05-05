#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <cstdlib>
#include <string>

class Config {
public:
    [[nodiscard]] static std::string runtime_dir() {
        const char* xdg = std::getenv("XDG_RUNTIME_DIR");
        if (xdg != nullptr && xdg[0] != '\0') {
            return std::string(xdg);
        }
        return "/tmp";
    }

    [[nodiscard]] static std::string telemetry_socket_path() {
        return runtime_dir() + "/brhll1222.sock";
    }

    [[nodiscard]] static std::string saude_log_path() {
        const char* override_env = std::getenv("BRHLL1222_LOG_DIR");
        if (override_env != nullptr && override_env[0] != '\0') {
            return std::string(override_env) + "/saude.json";
        }
        return "saude.json";
    }

    [[nodiscard]] static std::string errors_log_path() {
        const char* override_env = std::getenv("BRHLL1222_LOG_DIR");
        if (override_env != nullptr && override_env[0] != '\0') {
            return std::string(override_env) + "/errors.json";
        }
        return "errors.json";
    }
};

#endif
