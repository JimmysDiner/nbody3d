cmake_minimum_required(VERSION 3.20)
project(nbody3d)

set(CMAKE_CXX_STANDARD 17)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)

include_directories(/usr/include/glm)

add_executable(nbody3d
src/main.cpp
src/body.cpp
src/simulation.cpp
)

target_include_directories(nbody3d PRIVATE src)

target_link_libraries(nbody3d
OpenGL::GL
glfw
GLEW::GLEW
)