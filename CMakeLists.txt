cmake_minimum_required(VERSION 3.20)

project(mp LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(STATIC_BUILD_DEMO OFF CACHE BOOL "" FORCE)
add_subdirectory(include/static)

add_executable(cyPlayer
    src/main.cpp
    src/mp/cyPlayer.cpp
)

target_include_directories(cyPlayer PRIVATE Source)
target_link_libraries(cyPlayer PRIVATE static::static)
