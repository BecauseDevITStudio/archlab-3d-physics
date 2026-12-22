cmake_minimum_required(VERSION 3.15)
project(MiniStudio LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(RAYLIB_URL "https://github.com")
string(APPEND RAYLIB_URL "/raysan5/raylib/archive/refs/tags/5.5.tar.gz")

include(FetchContent)
FetchContent_Declare(
    raylib
    URL "${RAYLIB_URL}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

add_executable(mini_studio main.cpp)
target_link_libraries(mini_studio PRIVATE raylib)
