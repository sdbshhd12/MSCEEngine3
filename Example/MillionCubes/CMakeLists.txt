cmake_minimum_required(VERSION 3.19)

project(Example)

include(../../CMake/CommonMacros.txt)

SETUP_APP(MillionCubes "Example")

target_link_libraries(MillionCubes PRIVATE SharedUtils assimp)
