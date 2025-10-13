cmake_minimum_required(VERSION 3.12)

project(Example)

include(../../CMake/CommonMacros.txt)

include_directories(../../deps/src/vulkan/include)
include_directories(../../shared)

SETUP_APP(PBR "Example")

target_link_libraries(PBR PRIVATE SharedUtils)
