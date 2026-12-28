cmake_minimum_required(VERSION 3.21)     
project(arena VERSION 1.0.0 LANGUAGES CXX)

add_library(arena INTERFACE)
add_library(arena::arena ALIAS arena)

target_include_directories(arena INTERFACE  
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(arena INTERFACE cxx_std_20)

include(GNUInstallDirs)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(TARGETS arena EXPORT arenaTargets)

install(EXPORT arenaTargets
    NAMESPACE arena::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/arena
)

include(CMakePackageConfigHelpers)
configure_package_config_file(
    cmake/arenaConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/arenaConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/arena
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/arenaConfigVersion.cmake
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/arenaConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/arena)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/arenaConfig.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/arena)

if(PROJECT_IS_TOP_LEVEL)
    add_executable(frame_arena examples/frame_arena.cpp)
    target_link_libraries(frame_arena PRIVATE arena::arena)

    include(FetchContent)

    FetchContent_Declare(
        doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG v2.5.3
    )

    set(DOCTEST_NO_INSTALL ON)

    FetchContent_MakeAvailable(doctest)

    add_executable(arena_tests tests/arena_tests.cpp)
    target_link_libraries(arena_tests PRIVATE doctest::doctest arena::arena)

    enable_testing()
    add_test(NAME arena_tests COMMAND arena_tests)

    option(ARENA_BUILD_BENCHMARKS "Build the benchmark tools for arena" OFF)

    if(ARENA_BUILD_BENCHMARKS)
        set(BENCHMARK_ENABLE_TESTING OFF)
        set(BENCHMARK_ENABLE_INSTALL OFF)

        FetchContent_Declare(
            google_benchmark
            GIT_REPOSITORY https://github.com/google/benchmark.git
            GIT_TAG v1.10.0
        )

        FetchContent_MakeAvailable(google_benchmark)

        add_executable(arena_bench bench/arena_bench.cpp)
        target_link_libraries(arena_bench PRIVATE benchmark::benchmark arena::arena)
    endif()
endif()
