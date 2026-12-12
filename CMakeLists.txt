cmake_minimum_required(VERSION 3.21)
project(vrg VERSION 0.2.0 LANGUAGES CXX)

find_package(Vulkan REQUIRED)

add_library(vrg STATIC 
    src/usage.cpp
    src/error.cpp
    src/graph.cpp
    src/access_traits.cpp
    src/compiler.cpp
    src/executor.cpp)

add_library(vrg::vrg ALIAS vrg)

target_compile_features(vrg PUBLIC cxx_std_20)

target_compile_definitions(vrg PRIVATE VK_NO_PROTOTYPES)

target_include_directories(vrg PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

target_link_libraries(vrg PUBLIC Vulkan::Headers)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(vrg PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(vrg PRIVATE /W4)
endif()

option(VRG_BUILD_TESTS "Build vrg test suite" ${PROJECT_IS_TOP_LEVEL})
if(VRG_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()