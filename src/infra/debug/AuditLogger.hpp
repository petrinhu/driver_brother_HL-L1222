#include <fstream>
#include <iostream>
#include <string>

class AuditLogger {
public:
    static void log(const std::string& filename, const std::string& message) {
        std::ofstream file(filename, std::ios::app);
        if (file.is_open()) {
            file << "{\"timestamp\": \"2026-05-04T00:00:00Z\", \"message\": \"" << message << "\"}" << std::endl;
        }
    }
};
