# Standalone language project; frontend owns all required source and tooling.
cmake_minimum_required(VERSION 3.10)
project(limbo_compiler VERSION 0.12.0 LANGUAGES C)
include(CTest)
add_subdirectory(frontend)

# Executable module lowering uses the same owned Coco/R syntax frontend.
add_executable(limbo_dis
  dis/main.c dis/source.c dis/declarations.c dis/types.c dis/named_types.c dis/sign.c dis/linkage.c dis/literals.c
  dis/code.c dis/globals.c dis/channels.c dis/pick.c dis/pick_statement.c dis/case.c dis/arrays.c dis/alt.c dis/format.c dis/frame.c dis/operators.c dis/expressions.c dis/postfix.c dis/statements.c
  dis/write.c dis/symbols.c)
set_target_properties(limbo_dis PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_link_libraries(limbo_dis PRIVATE limbo_frontend)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(limbo_dis PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
