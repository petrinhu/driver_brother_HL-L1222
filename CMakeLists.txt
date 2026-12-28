cmake_minimum_required(VERSION 3.16)
project(BrotherHLL1222Driver LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type Sanitize (T4 — ASan + UBSan)
if(CMAKE_BUILD_TYPE STREQUAL "Sanitize")
    set(SANITIZE_FLAGS "-fsanitize=address,undefined -fno-omit-frame-pointer -g -O1")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${SANITIZE_FLAGS}")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${SANITIZE_FLAGS}")
    message(STATUS "Sanitize build: ASan + UBSan enabled")
endif()

# Build type Coverage (A6 / T1 — lcov + gcovr)
option(ENABLE_COVERAGE "Enable code coverage instrumentation" OFF)
if(ENABLE_COVERAGE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage -O0 -g")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    message(STATUS "Coverage instrumentation enabled (--coverage)")
endif()

# Encontrar Qt6 e GTest
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)
find_package(GTest REQUIRED)

# Includes
include_directories(include src)

# Biblioteca de Domínio
add_library(Domain INTERFACE)
target_include_directories(Domain INTERFACE src)

# Daemon (executável principal)
add_executable(driver_daemon
    src/main.cpp
    src/daemon/PrintDaemon.cpp
    src/domain/interface/ITelemetry.cpp
    src/infra/encoders/Mode9Codec.cpp
    src/infra/encoders/BrotherBlockEncoder.cpp
    src/infra/cups/CupsGateway.cpp
    src/infra/logging/StructuredLogger.cpp
    src/infra/telemetry/TelemetryServer.cpp
)
target_link_libraries(driver_daemon PRIVATE Domain)
# Hardening: PIE+RELRO+canary+NX (T7)
target_compile_options(driver_daemon PRIVATE -fstack-protector-strong -fPIE -D_FORTIFY_SOURCE=2 -O2)
target_link_options(driver_daemon PRIVATE -pie -Wl,-z,relro,-z,now,-z,noexecstack)

# CLI usb-decode (parser pcap usbmon)
add_executable(usb-decode
    src/cli/usb_decode_main.cpp
)
target_compile_options(usb-decode PRIVATE -fstack-protector-strong -fPIE -D_FORTIFY_SOURCE=2 -O2)
target_link_options(usb-decode PRIVATE -pie -Wl,-z,relro,-z,now,-z,noexecstack)

# CLI brhll1222-admin (E12.2.1)
add_executable(brhll1222-admin
    src/cli/admin_main.cpp
    src/infra/brcustom/BrcmPackage.cpp
    src/infra/encoders/BrotherAdminJob.cpp
    src/infra/usb/BackchannelReader.cpp
    src/infra/usb/LibusbBackchannel.cpp
    src/infra/usb/BrotherPrinterStatus.cpp
    src/infra/usb/PjlResponseParser.cpp
    src/infra/usb/UsbDiscovery.cpp
)
# CMAKE_DL_LIBS: dlopen/dlsym (libusb carregado em runtime, sem dep de build).
target_link_libraries(brhll1222-admin PRIVATE Domain ${CMAKE_DL_LIBS})
target_compile_options(brhll1222-admin PRIVATE -fstack-protector-strong -fPIE -D_FORTIFY_SOURCE=2 -O2)
target_link_options(brhll1222-admin PRIVATE -pie -Wl,-z,relro,-z,now,-z,noexecstack)

# CUPS filter rastertobrother (E9.1.2 + MEM.3.2 deteccao MEMORY FULL)
add_executable(rastertobrother
    src/infra/cups/rastertobrother.cpp
    src/infra/cups/MemoryFullDetector.cpp
    src/infra/usb/PjlResponseParser.cpp
    src/infra/usb/UsbFlowController.cpp
    src/infra/encoders/BrotherBlockEncoder.cpp
    src/infra/encoders/Mode9Codec.cpp
    src/infra/encoders/RasterDownscale.cpp
    src/infra/encoders/PageDownscaler.cpp
)
# cups (nao so cupsimage): cupsBackChannelRead vive em libcups. O filtro
# le o back-channel via API CUPS, NAO via libusb (backend detem o claim).
target_link_libraries(rastertobrother PRIVATE Domain cupsimage cups)
target_compile_options(rastertobrother PRIVATE -fstack-protector-strong -fPIE -D_FORTIFY_SOURCE=2 -O2)
target_link_options(rastertobrother PRIVATE -pie -Wl,-z,relro,-z,now,-z,noexecstack)

# Testes
enable_testing()
find_package(GTest REQUIRED)
add_executable(test_print_daemon
    tests/unit/test_print_daemon.cpp
    src/daemon/PrintDaemon.cpp
    src/domain/interface/ITelemetry.cpp
    src/infra/cups/CupsGateway.cpp
)
target_link_libraries(test_print_daemon PRIVATE GTest::gtest_main Domain)

add_executable(test_telemetry_event
    tests/unit/test_telemetry_event.cpp
    src/domain/interface/ITelemetry.cpp
)
target_link_libraries(test_telemetry_event PRIVATE GTest::gtest_main Domain)

add_executable(test_logger
    tests/unit/test_logger.cpp
    src/infra/logging/StructuredLogger.cpp
)
target_link_libraries(test_logger PRIVATE GTest::gtest_main Domain)

add_executable(test_mode9
    tests/unit/test_mode9.cpp
    src/infra/encoders/Mode9Codec.cpp
)
target_link_libraries(test_mode9 PRIVATE GTest::gtest_main Domain)

add_executable(test_brother_block_encoder
    tests/unit/test_brother_block_encoder.cpp
    src/infra/encoders/BrotherBlockEncoder.cpp
    src/infra/encoders/Mode9Codec.cpp
)
target_link_libraries(test_brother_block_encoder PRIVATE GTest::gtest_main Domain)

# MEM.3.1 — kernel de decimacao 2x2 OR (raster 1bpp 600 -> 300 dpi).
add_executable(test_raster_downscale
    tests/unit/test_raster_downscale.cpp
    src/infra/encoders/RasterDownscale.cpp
)
target_link_libraries(test_raster_downscale PRIVATE GTest::gtest_main Domain)

# MEM.3.1 — estimador de footprint + decisao adaptativa 600/300 por pagina.
add_executable(test_page_downscaler
    tests/unit/test_page_downscaler.cpp
    src/infra/encoders/PageDownscaler.cpp
    src/infra/encoders/RasterDownscale.cpp
    src/infra/encoders/BrotherBlockEncoder.cpp
    src/infra/encoders/Mode9Codec.cpp
)
target_link_libraries(test_page_downscaler PRIVATE GTest::gtest_main Domain)

add_executable(test_pjl_parser
    tests/unit/test_pjl_parser.cpp
    src/infra/usb/PjlResponseParser.cpp
)
target_link_libraries(test_pjl_parser PRIVATE GTest::gtest_main Domain)

add_executable(test_backchannel_reader
    tests/unit/test_backchannel_reader.cpp
    src/infra/usb/BackchannelReader.cpp
    src/infra/usb/LibusbBackchannel.cpp
    src/infra/usb/PjlResponseParser.cpp
)
target_link_libraries(test_backchannel_reader PRIVATE GTest::gtest_main Domain ${CMAKE_DL_LIBS})

add_executable(test_printer_status
    tests/unit/test_printer_status.cpp
    src/infra/usb/BrotherPrinterStatus.cpp
    src/infra/usb/BackchannelReader.cpp
    src/infra/usb/LibusbBackchannel.cpp
    src/infra/usb/PjlResponseParser.cpp
)
target_link_libraries(test_printer_status PRIVATE GTest::gtest_main Domain ${CMAKE_DL_LIBS})

# MEM.3.2 — detector de MEMORY FULL (oraculo do filtro CUPS, sem hardware).
add_executable(test_memory_full_detector
    tests/unit/test_memory_full_detector.cpp
    src/infra/cups/MemoryFullDetector.cpp
    src/infra/usb/PjlResponseParser.cpp
    src/infra/usb/UsbFlowController.cpp
)
target_link_libraries(test_memory_full_detector PRIVATE GTest::gtest_main Domain)

# MEM.3.2 — transporte libusb do back-channel + fallback do reader.
add_executable(test_libusb_backchannel
    tests/unit/test_libusb_backchannel.cpp
    src/infra/usb/LibusbBackchannel.cpp
    src/infra/usb/BackchannelReader.cpp
    src/infra/usb/PjlResponseParser.cpp
)
target_link_libraries(test_libusb_backchannel PRIVATE GTest::gtest_main Domain ${CMAKE_DL_LIBS})

add_executable(test_flow_controller
    tests/unit/test_flow_controller.cpp
    src/infra/usb/UsbFlowController.cpp
)
target_link_libraries(test_flow_controller PRIVATE GTest::gtest_main Domain)

add_executable(test_usb_discovery
    tests/unit/test_usb_discovery.cpp
    src/infra/usb/UsbDiscovery.cpp
)
target_link_libraries(test_usb_discovery PRIVATE GTest::gtest_main Domain)

add_executable(test_brcm_package
    tests/unit/test_brcm_package.cpp
    src/infra/brcustom/BrcmPackage.cpp
)
target_link_libraries(test_brcm_package PRIVATE GTest::gtest_main Domain)

add_executable(test_admin_job
    tests/unit/test_admin_job.cpp
    src/infra/encoders/BrotherAdminJob.cpp
)
target_link_libraries(test_admin_job PRIVATE GTest::gtest_main Domain)

# Codec EDPK Brother — usa OpenSSL libcrypto do sistema. Spec proprietária
# Brother documentada em docs/research/edpk_format.md; encrypt/decrypt
# completos aguardam Ghidra de CryptoUtil.dll (E19).
find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)
add_executable(test_br_crypto_pjl
    tests/unit/test_br_crypto_pjl.cpp
    src/infra/crypto/BrCryptoPjl.cpp
)
target_link_libraries(test_br_crypto_pjl PRIVATE
    GTest::gtest_main Domain OpenSSL::Crypto)

# HTTP-USB Bridge — gateway REST minimalista sobre nossa pipeline CUPS
# (E21). Implementação raw socket POSIX, sem dependências externas.
add_executable(test_http_bridge
    tests/unit/test_http_bridge.cpp
    src/infra/http/HttpToUsbBridge.cpp
)
target_link_libraries(test_http_bridge PRIVATE
    GTest::gtest_main Domain Threads::Threads)

# Binary standalone brhll1222-bridge (E21.1.3) — daemon HTTP-USB.
add_executable(brhll1222-bridge
    src/cli/bridge_main.cpp
    src/infra/http/HttpToUsbBridge.cpp
)
target_link_libraries(brhll1222-bridge PRIVATE Domain Threads::Threads)
target_compile_options(brhll1222-bridge PRIVATE -fstack-protector-strong -fPIE -D_FORTIFY_SOURCE=2 -O2)
target_link_options(brhll1222-bridge PRIVATE -pie -Wl,-z,relro,-z,now,-z,noexecstack)

# CLI brhll1222-edpk (E22.1.3) — inspect/decrypt EDPK containers.
add_executable(brhll1222-edpk
    src/cli/edpk_main.cpp
    src/infra/crypto/BrCryptoPjl.cpp
)
target_link_libraries(brhll1222-edpk PRIVATE Domain OpenSSL::Crypto)
target_compile_options(brhll1222-edpk PRIVATE -fstack-protector-strong -fPIE -D_FORTIFY_SOURCE=2 -O2)
target_link_options(brhll1222-edpk PRIVATE -pie -Wl,-z,relro,-z,now,-z,noexecstack)

# CTest: every executable named test_* above registers its own cases, so a new one needs no list.
include(GoogleTest)
get_property(ALL_TARGETS DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
list(FILTER ALL_TARGETS INCLUDE REGEX "^test_")
foreach(TEST_TARGET IN LISTS ALL_TARGETS)
    gtest_discover_tests(${TEST_TARGET})
endforeach()
add_test(NAME driver_daemon_pipeline
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/integration/test_driver_tdd.sh)
set_tests_properties(driver_daemon_pipeline PROPERTIES
    ENVIRONMENT "DRIVER_DAEMON_BIN=$<TARGET_FILE:driver_daemon>")

# Fuzz harness (T3 — libFuzzer; requer Clang com -fsanitize=fuzzer)
option(ENABLE_FUZZ "Enable libFuzzer encoder harness (requires Clang)" OFF)
if(ENABLE_FUZZ)
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        message(FATAL_ERROR "ENABLE_FUZZ requires Clang (CMAKE_CXX_COMPILER=clang++)")
    endif()
    add_executable(encoder_fuzz
        tests/fuzz/encoder_fuzz.cpp
        src/infra/encoders/BrotherBlockEncoder.cpp
        src/infra/encoders/Mode9Codec.cpp
    )
    target_link_libraries(encoder_fuzz PRIVATE Domain)
    # UBSan only (sem ASan): ASan + libFuzzer estoura RSS em runners
    # pequenos (codeberg-small) por quarentena de heap. UBSan tem
    # footprint mínimo e cobre integer overflow / null deref.
    target_compile_options(encoder_fuzz PRIVATE -fsanitize=fuzzer,undefined -g -O1)
    target_link_options(encoder_fuzz PRIVATE -fsanitize=fuzzer,undefined)
endif()

# GUI
qt6_add_resources(GUI_RESOURCES
    assets/temas/breeze/breeze.qrc
)

add_executable(brhll1222gui
    src/gui/main.cpp
    src/gui/MainWindow.cpp
    src/gui/MainWindow.hpp
    src/gui/TelemetryClient.hpp
    src/gui/LogViewerWidget.hpp
    src/gui/LogViewerWidget.cpp
    src/gui/PrintQueueModel.hpp
    src/gui/StatusTab.hpp
    src/gui/StatusTab.cpp
    src/gui/AdminTab.hpp
    src/gui/AdminTab.cpp
    src/gui/PressureTab.hpp
    src/gui/PressureTab.cpp
    src/infra/usb/BackchannelReader.cpp
    src/infra/usb/LibusbBackchannel.cpp
    src/infra/usb/BrotherPrinterStatus.cpp
    src/infra/usb/PjlResponseParser.cpp
    src/infra/usb/UsbDiscovery.cpp
    src/infra/encoders/BrotherAdminJob.cpp
    ${GUI_RESOURCES}
)
target_link_libraries(brhll1222gui PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network ${CMAKE_DL_LIBS})
set_target_properties(brhll1222gui PROPERTIES AUTOMOC ON)

# i18n — translations (lupdate / lrelease)
find_package(Qt6 OPTIONAL_COMPONENTS LinguistTools)
if(Qt6LinguistTools_FOUND)
    set(TS_FILES translations/brhll1222_pt_BR.ts translations/brhll1222_en.ts)
    qt6_add_translations(brhll1222gui TS_FILES ${TS_FILES})
endif()

# Lint targets (T2 — análise estática)
find_program(CPPCHECK_EXE NAMES cppcheck)
find_program(CLANG_TIDY_EXE NAMES clang-tidy)

if(CPPCHECK_EXE)
    add_custom_target(cppcheck
        COMMAND ${CPPCHECK_EXE}
            --enable=warning,performance,portability
            --error-exitcode=1
            --inline-suppr
            --suppress=missingIncludeSystem
            --suppress=unusedFunction
            --suppress=unknownMacro
            --suppress=*:${CMAKE_SOURCE_DIR}/src/gui/*
            --std=c++20
            --quiet
            -I${CMAKE_SOURCE_DIR}/src
            ${CMAKE_SOURCE_DIR}/src
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "Running cppcheck"
        VERBATIM
    )
endif()

if(CLANG_TIDY_EXE)
    # Foco em domínio + infra (GUI Qt-heavy fica fora; rodar manual quando refatorar)
    set(TIDY_SOURCES
        ${CMAKE_SOURCE_DIR}/src/main.cpp
        ${CMAKE_SOURCE_DIR}/src/daemon/PrintDaemon.cpp
        ${CMAKE_SOURCE_DIR}/src/infra/encoders/Mode9Codec.cpp
        ${CMAKE_SOURCE_DIR}/src/infra/encoders/BrotherBlockEncoder.cpp
        ${CMAKE_SOURCE_DIR}/src/infra/cups/CupsGateway.cpp
        ${CMAKE_SOURCE_DIR}/src/infra/telemetry/TelemetryServer.cpp
    )
    add_custom_target(clang-tidy
        COMMAND ${CLANG_TIDY_EXE}
            -p=${CMAKE_BINARY_DIR}
            --quiet
            ${TIDY_SOURCES}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Running clang-tidy (report only — see .clang-tidy for checks)"
        VERBATIM
    )
endif()

if(CPPCHECK_EXE AND CLANG_TIDY_EXE)
    add_custom_target(lint DEPENDS cppcheck clang-tidy)
endif()

# Coverage report target (requires -DENABLE_COVERAGE=ON build)
find_program(GCOVR_EXE NAMES gcovr)
find_program(LCOV_EXE NAMES lcov)
find_program(GENHTML_EXE NAMES genhtml)

if(ENABLE_COVERAGE AND GCOVR_EXE)
    add_custom_target(coverage-gcovr
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/coverage
        COMMAND ./test_mode9
        COMMAND ./test_brother_block_encoder
        COMMAND ${GCOVR_EXE}
            --root ${CMAKE_SOURCE_DIR}
            --filter ${CMAKE_SOURCE_DIR}/src
            --exclude ${CMAKE_SOURCE_DIR}/src/gui
            --html-details ${CMAKE_BINARY_DIR}/coverage/index.html
            --xml ${CMAKE_BINARY_DIR}/coverage/coverage.xml
            --print-summary
            --fail-under-line 30
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "gcovr coverage report → build/coverage/"
        VERBATIM
    )
endif()

if(ENABLE_COVERAGE AND LCOV_EXE AND GENHTML_EXE)
    add_custom_target(coverage-lcov
        COMMAND ${LCOV_EXE} --zerocounters --directory ${CMAKE_BINARY_DIR}
        COMMAND ./test_mode9
        COMMAND ./test_brother_block_encoder
        COMMAND ./test_print_daemon
        COMMAND ./test_logger
        COMMAND ${LCOV_EXE} --capture --directory ${CMAKE_BINARY_DIR}
            --output-file ${CMAKE_BINARY_DIR}/coverage.info
            --no-external
            --base-directory ${CMAKE_SOURCE_DIR}
            --ignore-errors mismatch,unused
        COMMAND ${LCOV_EXE} --remove ${CMAKE_BINARY_DIR}/coverage.info
            "*/tests/*" "*/gui/*" "*/build/*"
            --output-file ${CMAKE_BINARY_DIR}/coverage.info
            --ignore-errors unused
        COMMAND ${GENHTML_EXE} ${CMAKE_BINARY_DIR}/coverage.info
            --output-directory ${CMAKE_BINARY_DIR}/coverage-lcov
            --ignore-errors source
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "lcov coverage report → build/coverage-lcov/"
        VERBATIM
    )
endif()
