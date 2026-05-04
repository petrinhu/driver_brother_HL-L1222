cmake_minimum_required(VERSION 3.16)
project(BrotherHLL1222Driver LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Encontrar Qt6 e GTest
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(GTest REQUIRED)

# Includes
include_directories(include src)

# Biblioteca de Domínio
add_library(Domain src/domain/entities/PrintJob.hpp src/domain/interface/IPrinterEncoder.hpp)

# Filtro Raster (Infra)
add_executable(rastertobrother src/infra/cups/main.cpp src/infra/encoders/BrotherL1222Encoder.cpp)
target_link_libraries(rastertobrother PRIVATE Domain)

# Testes
enable_testing()
add_executable(test_encoder tests/unit/test_encoder.cpp src/infra/encoders/BrotherL1222Encoder.cpp)
target_link_libraries(test_encoder PRIVATE GTest::gtest_main Domain)
# GUI
add_executable(brhll1222gui src/gui/main.cpp src/gui/MainWindow.cpp)
target_link_libraries(brhll1222gui PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
set_target_properties(brhll1222gui PROPERTIES AUTOMOC ON)
