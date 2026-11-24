cmake_minimum_required(VERSION 3.16)
project(IslandMilkEA VERSION 2.0 LANGUAGES CXX)

option(AE_OPENMP "Habilitar paralelismo entre islas" ON)
option(AE_SANITIZERS "Habilitar AddressSanitizer y UndefinedBehaviorSanitizer" OFF)

add_library(island_ea STATIC
    include/implementation/problem.cpp
    include/implementation/instance_parser.cpp
    include/implementation/evaluation.cpp
    include/implementation/routing.cpp
    include/implementation/grasp.cpp
    include/implementation/genetic_operators.cpp
    include/implementation/island.cpp
    include/implementation/island_ea.cpp
)
target_compile_features(island_ea PUBLIC cxx_std_17)
target_include_directories(island_ea PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(island_ea PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(AE_OPENMP)
    find_package(OpenMP)
    if(OpenMP_CXX_FOUND)
        target_link_libraries(island_ea PUBLIC OpenMP::OpenMP_CXX)
    endif()
endif()
if(AE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(island_ea PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(island_ea PUBLIC -fsanitize=address,undefined)
endif()
add_executable(algorithm main/main.cpp)
target_link_libraries(algorithm PRIVATE island_ea)
enable_testing()
add_executable(ae_tests tests/test_main.cpp)
target_link_libraries(ae_tests PRIVATE island_ea)
add_test(NAME core_tests COMMAND ae_tests)
add_executable(ae_benchmark tests/benchmark_insertion.cpp)
target_link_libraries(ae_benchmark PRIVATE island_ea)
