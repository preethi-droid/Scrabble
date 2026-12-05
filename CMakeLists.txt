cmake_minimum_required(VERSION 3.16)
project(Scrabble LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

add_executable(scrabble
    src/main.cpp
    src/Game.cpp
    src/GameWindow.cpp)
target_link_libraries(scrabble PRIVATE sfml-graphics sfml-window sfml-system)
