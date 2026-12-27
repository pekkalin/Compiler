cmake_minimum_required(VERSION 3.20)
project(MyLang C)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()
if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wconversion)
endif()
option(ENABLE_ASAN "Enable AddressSanitizer" ON)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" ON)
include(cmake/Sanitizers.cmake OPTIONAL)
include_directories(${CMAKE_SOURCE_DIR}/include)
add_library(parser
  src/tokenizer.c
  src/parser.c
  src/type_checker.c
  src/interpreter.c
  src/util.c
  src/ast_json.c
  src/ast_visitor.c
  src/p_error.c
  src/p_memory.c
)
target_include_directories(parser PUBLIC ${CMAKE_SOURCE_DIR}/include)
add_executable(app
  src/main.c
)
target_link_libraries(app PRIVATE parser)
include(CTest)
add_subdirectory(tests)
install(TARGETS app RUNTIME DESTINATION bin)
