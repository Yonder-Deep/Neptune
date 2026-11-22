include(GoogleTest)

foreach(name angle pose frame pid)
  add_executable(${name}_test ${CMAKE_CURRENT_SOURCE_DIR}/../tests/${name}.cc)
  target_include_directories(${name}_test PRIVATE ${EIGEN3_INCLUDE_DIRS})
  target_link_libraries(${name}_test GTest::gtest_main)
  gtest_discover_tests(${name}_test)
endforeach()
