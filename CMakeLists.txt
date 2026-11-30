cmake_minimum_required(VERSION 3.16)
project(Chip8Emulator CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS On)


include(FetchContent)
FetchContent_Declare(
	glfw
	GIT_REPOSITORY https://github.com/glfw/glfw.git
	GIT_TAG 3.4
)

find_package(OpenGL REQUIRED)

add_executable(chip8
	src/main.cpp
	src/Chip8.cpp
)

target_include_directories(chip8 PRIVATE src external/glad/include)
target_link_libraries(chip8 PRIVATE glfw OpenGL::GL)