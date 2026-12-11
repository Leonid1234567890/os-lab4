cmake_minimum_required(VERSION 3.16)
project(Lab4 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(logger main.cpp serial.cpp storage.cpp)
add_executable(simulator simulator.cpp serial.cpp)

if (WIN32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(simulator PRIVATE Threads::Threads)
endif()