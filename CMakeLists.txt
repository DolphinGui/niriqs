cmake_minimum_required(VERSION 4.2)

cmake_policy(SET CMP0155 OLD) # clangd does not understand modules, will migrate to modules once clangd is fixed

project(NiriQS VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_program(mold mold REQUIRED)
set(CMAKE_LINKER_TYPE MOLD)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml)
find_package(PkgConfig REQUIRED)
include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
)

FetchContent_MakeAvailable(nlohmann_json)


FetchContent_Declare(
  Catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.15.3.tar.gz
)

FetchContent_MakeAvailable(Catch2)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(CTest)
include(Catch)

enable_testing()

qt_standard_project_setup()

qt_add_qml_module(NiriQS
    URI mtx.NiriQS
    VERSION 1.0
    PLUGIN_TARGET 
      NiriQSPlugin
    SOURCES
        niriqs.hpp
        niriqs.cpp
)

add_library(events events.cpp)

target_link_libraries(events PUBLIC nlohmann_json)

target_link_libraries(
    NiriQS
    PRIVATE Qt6::Core Qt6::Quick Qt6::Qml nlohmann_json fmt events
)

add_executable(event_tests event_tests.cpp)

target_link_libraries(event_tests PRIVATE nlohmann_json events Catch2::Catch2WithMain)
catch_discover_tests(event_tests)

install(
    TARGETS NiriQS NiriQSPlugin
    RUNTIME DESTINATION ${QT6_INSTALL_QML}/mtx/NiriQS
    LIBRARY DESTINATION ${QT6_INSTALL_QML}/mtx/NiriQS
)
install(
    FILES ${CMAKE_BINARY_DIR}/qmldir ${CMAKE_BINARY_DIR}/NiriQS.qmltypes
    DESTINATION ${QT6_INSTALL_QML}/mtx/NiriQS
)
