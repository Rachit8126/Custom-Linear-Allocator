cmake_minimum_required(VERSION 3.21)     
project(arena LANGUAGES CXX)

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
endif()
