cmake_minimum_required(VERSION 3.20)
project(http_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# CONFIGURE_DEPENDS picks up new files without re-running cmake
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(http_server ${SOURCES})
target_include_directories(http_server PRIVATE include)
target_compile_options(http_server PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)

# sanitizers in debug builds
if(CMAKE_BUILD_TYPE STREQUAL Debug)
    set(SANITIZERS -fsanitize=address,undefined -fno-sanitize-recover=all)
    target_compile_options(http_server PRIVATE -g3 -fno-omit-frame-pointer ${SANITIZERS})
    target_link_options(http_server PRIVATE ${SANITIZERS})
endif()
