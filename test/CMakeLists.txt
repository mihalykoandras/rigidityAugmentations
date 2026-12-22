find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(unit_tests
  linkedlist_test.cpp
  graph_test.cpp
  M-comp_test.cpp
  redund_test.cpp
)
target_link_libraries(unit_tests PRIVATE sparsity GTest::gtest_main)

gtest_discover_tests(unit_tests)
