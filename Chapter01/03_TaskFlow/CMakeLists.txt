cmake_minimum_required(VERSION 3.19)

project(Chapter01)

include(../../CMake/CommonMacros.txt)

SETUP_APP(Ch01_Sample02_GLFW "Chapter 01")

# 确保包含shared目录
target_include_directories(Ch01_Sample02_GLFW PRIVATE ${ENGINE_ROOT_DIR})

# 链接GLFW库和SharedUtils
target_link_libraries(Ch01_Sample02_GLFW glfw3 SharedUtils)

