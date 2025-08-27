add_executable(unit_tests
  test_parser.c
)
target_include_directories(unit_tests PRIVATE
  ${CMAKE_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(unit_tests PRIVATE parser)
add_test(NAME parser_tests COMMAND $<TARGET_FILE:unit_tests> -v)  
