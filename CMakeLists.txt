cmake_minimum_required(VERSION 3.20)

project(rigidityAugmentations LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Set after project() so it also overrides the standard set by a Conan toolchain.
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build the unit tests (requires GoogleTest)" ON)

# Core algorithms as a library, so they can be reused (e.g. by tests).
add_library(sparsity
  src/graph.cpp
  src/M-comp.cpp
  src/redund.cpp
)
target_include_directories(sparsity PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(rigidAugmentations src/main.cpp)
target_link_libraries(rigidAugmentations PRIVATE sparsity)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(sparsity PRIVATE -Wall -Wextra)
  target_compile_options(rigidAugmentations PRIVATE -Wall -Wextra)
endif()

install(TARGETS rigidAugmentations RUNTIME DESTINATION bin)

if(BUILD_TESTING)
  enable_testing()
  add_subdirectory(test)
endif()
