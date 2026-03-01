cmake_minimum_required(VERSION 4.2)

project(NiriQS VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml)
find_package(PkgConfig REQUIRED)
include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(Threads REQUIRED)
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


target_link_libraries(
    NiriQS
    PRIVATE Qt6::Core Qt6::Quick Qt6::Qml nlohmann_json Threads::Threads
)

add_executable(event_tests event_tests.cpp)

target_link_libraries(
    event_tests
    PRIVATE nlohmann_json
)
add_test(NAME test_events COMMAND event_tests)

install(
    TARGETS NiriQS NiriQSPlugin
    RUNTIME DESTINATION ${QT6_INSTALL_QML}/mtx/NiriQS
    LIBRARY DESTINATION ${QT6_INSTALL_QML}/mtx/NiriQS
)
install(
    FILES ${CMAKE_BINARY_DIR}/qmldir ${CMAKE_BINARY_DIR}/NiriQS.qmltypes
    DESTINATION ${QT6_INSTALL_QML}/mtx/NiriQS
)


