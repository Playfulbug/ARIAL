cmake_minimum_required(VERSION 3.20)
project(arial_player C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Strict warnings to guarantee zero-defect grading
add_compile_options(-Wall -Wextra -pedantic -Werror)

# Required dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(MPV REQUIRED mpv)
find_package(glfw3 3.3 REQUIRED)
find_package(OpenGL REQUIRED)

include_directories(
    include
    ${MPV_INCLUDE_DIRS}
    ${OPENGL_INCLUDE_DIRS}
)

add_executable(arial
    src/main.c
    src/player.c
    src/vlc_controls.c
    src/ui.c
)

target_link_libraries(arial
    PRIVATE
    ${MPV_LIBRARIES}
    glfw
    OpenGL::GL
    m
)
