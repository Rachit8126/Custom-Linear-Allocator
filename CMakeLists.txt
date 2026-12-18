cmake_minimum_required(VERSION 3.21)     
project(arena LANGUAGES CXX)

add_library(arena INTERFACE)
add_library(arena::arena ALIAS arena)

target_include_directories(arena INTERFACE include)
target_compile_features(arena INTERFACE cxx_std_20)

add_executable(frame_arena examples/frame_arena.cpp)
target_link_libraries(frame_arena PRIVATE arena::arena)