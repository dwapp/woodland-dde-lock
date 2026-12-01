cmake_minimum_required(VERSION 3.20)
project(woodland-dde-lock VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

include(CTest)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick DBus Test WaylandClient)
add_subdirectory(third_party/qt-session-lock)

add_executable(woodland-dde-lock
    src/app/main.cpp
    src/app/options.cpp
    src/app/options.h
)
target_link_libraries(woodland-dde-lock PRIVATE
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::DBus
    SessionLockQtInterface
)

add_executable(smokebuild-test tests/unit/smokebuild.cpp)
target_link_libraries(smokebuild-test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME smokebuild COMMAND smokebuild-test)

add_executable(options-test
    tests/unit/test_options.cpp
    src/app/options.cpp
    src/app/options.h
)
target_link_libraries(options-test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME options COMMAND options-test)
