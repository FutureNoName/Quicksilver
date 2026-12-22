cmake_minimum_required(VERSION 4.4)
project(Quicksilver LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)

add_subdirectory(editor/)
add_subdirectory(engine/)
add_subdirectory(tests/)
