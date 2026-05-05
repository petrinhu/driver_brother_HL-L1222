# Containerfile para teste do driver Brother HL-L1222
#
# Build:
#   podman build -t brhll1222 .
#
# Rodar suíte de testes (default):
#   podman run --rm brhll1222
#
# Shell interativo:
#   podman run --rm -it --entrypoint /bin/bash brhll1222
#
# Rodar daemon manualmente (com input via stdin):
#   echo -n -e '\xAA\xAA\xAA\xAA\xAA' | podman run --rm -i \
#     --entrypoint /usr/local/bin/brhll1222d brhll1222 > out.bin
#
# Smoke do fuzz (libFuzzer + UBSan, 60s):
#   podman run --rm -m 1g brhll1222 /opt/build-fuzz/encoder_fuzz \
#     /tmp/corpus -max_total_time=60 -rss_limit_mb=256
#
# Imagem espelha o ambiente do CI (.forgejo/workflows/driver.yaml):
# Fedora 43 minimal + GCC 15, Clang, Qt6, GTest/GMock.

FROM registry.fedoraproject.org/fedora-minimal:43 AS build

RUN dnf5 install -y --setopt=install_weak_deps=False \
        gcc-c++ \
        cmake \
        ninja-build \
        qt6-qtbase-devel \
        qt6-qtdeclarative-devel \
        qt6-linguist \
        python3 \
        gtest-devel \
        gmock-devel \
        cppcheck \
        clang-tools-extra \
        clang \
        compiler-rt \
        libasan \
        libubsan \
        lcov \
        file \
        && dnf5 clean all

WORKDIR /src
COPY . .

# Release build (binário e GUI)
RUN cmake -S . -B /opt/build -GNinja -DCMAKE_BUILD_TYPE=Release \
 && cmake --build /opt/build

# Sanitize build (test_encoder/daemon/logger sob ASan+UBSan)
RUN cmake -S . -B /opt/build-san -GNinja -DCMAKE_BUILD_TYPE=Sanitize \
 && cmake --build /opt/build-san --target test_encoder test_print_daemon test_logger

# Fuzz build (Clang + libFuzzer + UBSan apenas, sem ASan)
RUN CXX=clang++ cmake -S . -B /opt/build-fuzz -GNinja \
        -DENABLE_FUZZ=ON -DCMAKE_BUILD_TYPE=Debug \
 && cmake --build /opt/build-fuzz --target encoder_fuzz

# Instala daemon em PATH para chamada simples
RUN install -Dm755 /opt/build/driver_daemon /usr/local/bin/brhll1222d

# Entrypoint default: roda toda suíte de testes
RUN cat > /usr/local/bin/run-tests <<'EOF'
#!/bin/bash
set -e
echo "=== unit: encoder ==="
/opt/build/test_encoder
echo "=== unit: print_daemon ==="
/opt/build/test_print_daemon
echo "=== unit: logger ==="
/opt/build/test_logger
echo "=== sanitize: encoder (ASan+UBSan) ==="
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
    /opt/build-san/test_encoder
echo "=== integration: TDD ==="
cd /src
DRIVER_DAEMON_BIN=/opt/build/driver_daemon python3 tests/integration/test_driver_tdd.py
echo "=== TODOS OS TESTES OK ==="
EOF
RUN chmod +x /usr/local/bin/run-tests

ENTRYPOINT ["/usr/local/bin/run-tests"]
