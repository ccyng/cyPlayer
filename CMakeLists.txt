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
    src/mp/Alphabet.cpp
    src/mp/Atlas.cpp
    src/mp/AudioPlayer.cpp
    src/mp/Discord.cpp
    src/mp/ImageHost.cpp
    src/mp/Song.cpp
    src/mp/Texture.cpp
    src/mp/cyPlayer.cpp
)

set(EMBED_HEADER ${CMAKE_CURRENT_BINARY_DIR}/generated/embed.h)
file(GLOB EMBED_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/embed/*)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${EMBED_FILES})
file(WRITE ${EMBED_HEADER} "#pragma once\n")
foreach(EMBED_FILE ${EMBED_FILES})
    get_filename_component(EMBED_NAME ${EMBED_FILE} NAME)
    string(MAKE_C_IDENTIFIER ${EMBED_NAME} EMBED_NAME)
    file(READ ${EMBED_FILE} EMBED_HEX HEX)
    string(REGEX REPLACE "(..)" "0x\\1," EMBED_BYTES "${EMBED_HEX}")
    file(APPEND ${EMBED_HEADER} "inline const unsigned char ${EMBED_NAME}[] = { ${EMBED_BYTES} };\n")
endforeach()

target_include_directories(cyPlayer PRIVATE Source ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(cyPlayer PRIVATE static::static)
