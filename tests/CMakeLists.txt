add_executable(unit_tests
  test_parser.c
)
target_include_directories(unit_tests PRIVATE
  ${CMAKE_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(unit_tests PRIVATE parser)
add_test(NAME parser_tests COMMAND $<TARGET_FILE:unit_tests> -v)

add_executable(interpreter_tests
  test_interpreter.c
)
target_include_directories(interpreter_tests PRIVATE
  ${CMAKE_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(interpreter_tests PRIVATE parser)
add_test(NAME interpreter_tests COMMAND $<TARGET_FILE:interpreter_tests> -v)

add_executable(type_checker_tests
  test_type_checker.c
)
target_include_directories(type_checker_tests PRIVATE
  ${CMAKE_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(type_checker_tests PRIVATE parser)
add_test(NAME type_checker_tests COMMAND $<TARGET_FILE:type_checker_tests> -v)

# Runs the real program from a file, with input from stdin
if(UNIX)
  add_test(NAME app_collatz COMMAND sh -c "echo 6 | '$<TARGET_FILE:app>' '${CMAKE_SOURCE_DIR}/examples/collatz.txt'")
  set_tests_properties(app_collatz PROPERTIES PASS_REGULAR_EXPRESSION "^6\n3\n10\n5\n16\n8\n4\n2\n1\n$")
endif()
