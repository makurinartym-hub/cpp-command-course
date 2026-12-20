cmake_minimum_required(VERSION 3.23)
project(CommandCourse VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(ENABLE_CLANG_TIDY "Run clang-tidy while compiling project sources" OFF)

if(ENABLE_CLANG_TIDY)
    find_program(CLANG_TIDY_EXECUTABLE NAMES clang-tidy-18 clang-tidy REQUIRED)
    set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXECUTABLE}")
endif()


if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(ENABLE_SANITIZERS)
    if(NOT MSVC AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
        add_link_options(-fsanitize=address,undefined)
    else()
        message(FATAL_ERROR "ENABLE_SANITIZERS requires GCC or Clang with GNU-style flags")
    endif()
endif()

option(ENABLE_COVERAGE "Collect GCC gcov coverage" OFF)
if(ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR "ENABLE_COVERAGE requires GCC")
    endif()
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

find_package(Threads REQUIRED)

add_library(command_core STATIC src/commands.cpp src/serializer.cpp)
target_include_directories(command_core PUBLIC include)
target_link_libraries(command_core PUBLIC Threads::Threads)

add_executable(command_demo src/main.cpp)
target_link_libraries(command_demo PRIVATE command_core)

include(CTest)
if(BUILD_TESTING)
    find_package(Catch2 2.13 CONFIG REQUIRED)
    add_executable(command_tests tests/tests.cpp)
    target_link_libraries(command_tests PRIVATE command_core Catch2::Catch2)
    add_test(NAME command_unit_tests COMMAND command_tests)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/demo")
    add_test(NAME command_demo_smoke COMMAND command_demo)
    set_tests_properties(command_demo_smoke PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/demo")
endif()

install(TARGETS command_demo RUNTIME DESTINATION bin)
install(FILES README.md LICENSE docs/USER_GUIDE.md DESTINATION .)
set(CPACK_GENERATOR ZIP)
include(CPack)
