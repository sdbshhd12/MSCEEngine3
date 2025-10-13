cmake_minimum_required(VERSION 3.19)

project(Example)

include(../../CMake/CommonMacros.txt)

SETUP_APP(FinalScene "Example")

target_link_libraries(FinalScene PRIVATE SharedUtils assimp meshoptimizer)
