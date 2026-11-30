cmake_minimum_required(VERSION 3.16)
project(Chip8Emulator CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenGL REQUIRED)

add_executable(chip8
	src/main.cpp
	src/Chip8.cpp
	common/glad/glad.c
)

target_include_directories(chip8 PRIVATE 
	src 
	common/glad
	common/shader
	dependencies/include
)

target_link_libraries(chip8 PRIVATE 
	"${CMAKE_CURRENT_SOURCE_DIR}/dependencies/lib/glfw3.lib"
	OpenGL::GL
)