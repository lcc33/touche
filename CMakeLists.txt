cmake_minimum_required(VERSION 3.20)

project(touche LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(touche
    src/main.cpp
)

target_compile_definitions(touche PRIVATE
    TOUCHE_ASSET_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/assets/"
)

find_package(raylib CONFIG QUIET)

if (NOT raylib_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
    )
    FetchContent_MakeAvailable(raylib)
endif()

target_link_libraries(touche PRIVATE raylib)

if (MSVC)
    target_compile_options(touche PRIVATE /W4)
else()
    target_compile_options(touche PRIVATE -Wall -Wextra -Wpedantic)
endif()
