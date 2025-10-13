cmake_minimum_required(VERSION 3.19)

project(Example)

include(../../CMake/CommonMacros.txt)

SETUP_APP(AnimationMorph "Chapter 09")

target_link_libraries(AnimationMorph PRIVATE SharedUtils assimp)