cmake_minimum_required(VERSION 3.20)
project(woodland-dde-lock VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(COMMAND qt_policy)
    qt_policy(SET QTP0001 NEW)
endif()

include(CTest)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick DBus Test WaylandClient)
add_subdirectory(third_party/qt-session-lock)

qt_add_executable(woodland-dde-lock
    src/app/main.cpp
    src/app/options.cpp
    src/app/options.h
    src/app/lockcontroller.cpp
    src/app/lockcontroller.h
    src/app/screencontroller.cpp
    src/app/screencontroller.h
    src/backends/authbackend.cpp
    src/backends/authbackend.h
    src/backends/authtypes.h
    src/backends/securetoken.cpp
    src/backends/securetoken.h
    src/backends/powerbackend.cpp
    src/backends/powerbackend.h
    src/backends/userbackend.cpp
    src/backends/userbackend.h
    src/backends/wallpaperbackend.cpp
    src/backends/wallpaperbackend.h
)
qt_add_qml_module(woodland-dde-lock
    URI WoodlandDdeLock
    VERSION 1.0
    QML_FILES
        src/qml/Main.qml
        src/qml/LockScreen.qml
        src/qml/LockView.qml
        src/qml/ShutdownView.qml
        src/qml/UserList.qml
)
target_include_directories(woodland-dde-lock PRIVATE
    third_party/qt-session-lock/src
    ${CMAKE_BINARY_DIR}/third_party/qt-session-lock
)
target_link_libraries(woodland-dde-lock PRIVATE
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::DBus
    Qt6::WaylandClientPrivate
    SessionLockQtInterface
    SessionLockQtQml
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

add_executable(authtypes-test tests/unit/test_authtypes.cpp)
target_link_libraries(authtypes-test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME authtypes COMMAND authtypes-test)

add_executable(privatebus-test
    tests/unit/test_privatebus.cpp
    tests/fakes/privatebus.cpp
    tests/fakes/privatebus.h
)
target_link_libraries(privatebus-test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME privatebus COMMAND privatebus-test)

add_executable(authbackend-test
    tests/unit/test_authbackend.cpp
    tests/fakes/privatebus.cpp
    tests/fakes/privatebus.h
    tests/fakes/fakeauthenticate.cpp
    tests/fakes/fakeauthenticate.h
    src/backends/authbackend.cpp
    src/backends/authbackend.h
    src/backends/authtypes.h
    src/backends/securetoken.cpp
    src/backends/securetoken.h
)
target_link_libraries(authbackend-test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME authbackend COMMAND authbackend-test)

add_executable(powerbackend-test
    tests/unit/test_powerbackend.cpp
    tests/fakes/privatebus.cpp
    tests/fakes/privatebus.h
    tests/fakes/fakesessionmanager.cpp
    tests/fakes/fakesessionmanager.h
    src/backends/powerbackend.cpp
    src/backends/powerbackend.h
)
target_link_libraries(powerbackend-test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME powerbackend COMMAND powerbackend-test)

add_executable(userbackend-test
    tests/unit/test_userbackend.cpp
    tests/fakes/privatebus.cpp
    tests/fakes/privatebus.h
    tests/fakes/fakeaccounts.cpp
    tests/fakes/fakeaccounts.h
    src/backends/userbackend.cpp
    src/backends/userbackend.h
)
target_link_libraries(userbackend-test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME userbackend COMMAND userbackend-test)

add_executable(wallpaperbackend-test
    tests/unit/test_wallpaperbackend.cpp
    tests/fakes/privatebus.cpp
    tests/fakes/privatebus.h
    tests/fakes/fakeaccounts.cpp
    tests/fakes/fakeaccounts.h
    src/backends/userbackend.cpp
    src/backends/userbackend.h
    src/backends/wallpaperbackend.cpp
    src/backends/wallpaperbackend.h
)
target_link_libraries(wallpaperbackend-test PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME wallpaperbackend COMMAND wallpaperbackend-test)
