cmake_minimum_required(VERSION 3.16)
project(LineFollowerGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets SerialPort Network)

qt_add_executable(LineFollowerGUI
    main.cpp
    protocol.h      protocol.cpp
    MainWindow.h    MainWindow.cpp
)

target_link_libraries(LineFollowerGUI PRIVATE Qt6::Widgets Qt6::SerialPort Qt6::Network)
set_target_properties(LineFollowerGUI PROPERTIES WIN32_EXECUTABLE TRUE)
