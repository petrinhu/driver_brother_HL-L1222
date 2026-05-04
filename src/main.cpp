#include "daemon/PrintDaemon.hpp"
#include "infra/encoders/BrotherL1222Encoder.hpp"
#include <memory>

int main() {
    auto encoder = std::make_unique<BrotherL1222Encoder>();
    PrintDaemon daemon(std::move(encoder));
    daemon.run();
    return 0;
}
