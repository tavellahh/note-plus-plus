cmake_minimum_required(VERSION 3.21)

# Has to be set before project() to take effect.
set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum macOS version")

project(NotePlusPlus
    VERSION 1.2.0
    DESCRIPTION "A text editor for macOS"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core5Compat Svg PrintSupport)

include(${CMAKE_SOURCE_DIR}/cmake/Scintilla.cmake)

add_subdirectory(src)

option(NOTE_TESTS "Build the automated tests" OFF)
if(NOTE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
