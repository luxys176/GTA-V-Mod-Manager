
cmake_minimum_required(VERSION 3.16)

project(GTAVModManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(GTAVModManager
    src/main.cpp
    src/renderer.cpp
    src/graphics.cpp
    src/controller.cpp
    src/ui.cpp
    src/config.cpp
)

target_include_directories(GTAVModManager PRIVATE src)
