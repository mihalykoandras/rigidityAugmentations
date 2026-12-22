cmake_minimum_required(VERSION 3.14)

project(rigidityAugmentations LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Core algorithms as a library, so they can be reused (e.g. by tests).
add_library(sparsity
  graph.cpp
  M-comp.cpp
  redund.cpp
)
target_include_directories(sparsity PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(sparsity PUBLIC cxx_std_14)
set_target_properties(sparsity PROPERTIES CXX_EXTENSIONS OFF)

add_executable(rigidAugmentations main.cpp)
target_link_libraries(rigidAugmentations PRIVATE sparsity)
set_target_properties(rigidAugmentations PROPERTIES CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(sparsity PRIVATE -Wall -Wextra)
  target_compile_options(rigidAugmentations PRIVATE -Wall -Wextra)
endif()

install(TARGETS rigidAugmentations RUNTIME DESTINATION bin)
