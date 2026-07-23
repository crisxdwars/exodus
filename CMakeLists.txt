cmake_minimum_required(VERSION 3.16)
project(hypr_qt_launcher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(hypr_qt_launcher main.cpp)
target_link_libraries(hypr_qt_launcher PRIVATE Qt6::Widgets)