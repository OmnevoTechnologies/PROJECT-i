# PROJECT-i physics core: a standalone C++ library with no dependency on Unreal.
#
#   cmake -S . -B build
#   cmake --build build
#   ctest --test-dir build --output-on-failure
cmake_minimum_required(VERSION 3.20)
project(PhysicsCore VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Determinism: never let the compiler reorder or approximate floating-point maths.
if (MSVC)
  add_compile_options(/fp:strict /W4 /WX /permissive-)
else()
  add_compile_options(-ffp-contract=off -fno-fast-math -Wall -Wextra -Wshadow -Wconversion -Werror)
endif()

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/src/version_generated.h.in
  ${CMAKE_CURRENT_BINARY_DIR}/generated/version_generated.h)

add_library(physics_core STATIC
  src/flight.cpp
  src/flight_computer.cpp
  src/flight_plan.cpp
  src/flight_recorder.cpp
  src/gimbal.cpp
  src/gust.cpp
  src/rigid_body.cpp
  src/sensors.cpp
  src/ship.cpp
  src/ship_stats.cpp
  src/telemetry.cpp
  src/version.cpp)
target_include_directories(physics_core
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
# JSON reader (nlohmann/json 3.11.3, single header, MIT licence). Used inside the library only.
target_include_directories(physics_core SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann)

# Command-line launch tool: fly a ship file through a plan and print a table.
add_library(launch_tool STATIC tools/launch.cpp)
target_link_libraries(launch_tool PUBLIC physics_core)
add_executable(physics_core_launch tools/launch_main.cpp)
target_link_libraries(physics_core_launch PRIVATE launch_tool)

# Tests (doctest, a single header kept in third_party so no download is needed).
add_executable(physics_core_tests
  tests/test_flight_computer.cpp
  tests/test_flight_plan.cpp
  tests/test_gimbal.cpp
  tests/test_gust.cpp
  tests/test_launch_tool.cpp
  tests/test_main.cpp
  tests/test_rigid_body.cpp
  tests/test_sensors.cpp
  tests/test_setup.cpp
  tests/test_ship.cpp
  tests/test_ship_stats.cpp
  tests/test_telemetry.cpp
  tests/test_validation_saturn_v.cpp)
target_link_libraries(physics_core_tests PRIVATE physics_core launch_tool)
target_compile_definitions(physics_core_tests PRIVATE
  PHYSICS_CORE_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples"
  PHYSICS_CORE_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}")
target_include_directories(physics_core_tests SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/doctest)

enable_testing()
add_test(NAME physics_core_tests COMMAND physics_core_tests)
