# Builds the ShipCore physics library outside Unreal, with its tests and a demo.
#   cmake -S Tests/ShipCoreTests -B build/ShipCoreTests
#   cmake --build build/ShipCoreTests
#   ctest --test-dir build/ShipCoreTests --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(ShipCoreTests CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SHIPCORE_DIR ${CMAKE_CURRENT_LIST_DIR}/../../Source/ShipCore)

# Every ShipCore source except the Unreal module stub.
file(GLOB SHIPCORE_SOURCES ${SHIPCORE_DIR}/Private/*.cpp)
list(FILTER SHIPCORE_SOURCES EXCLUDE REGEX ".*ShipCoreModule\\.cpp$")

add_library(ShipCore STATIC ${SHIPCORE_SOURCES})
target_include_directories(ShipCore PUBLIC ${SHIPCORE_DIR}/Public)
if (MSVC)
  target_compile_options(ShipCore PRIVATE /W4 /WX)
else()
  target_compile_options(ShipCore PRIVATE -Wall -Wextra -Wshadow -Werror)
endif()

add_executable(shipcore_tests tests.cpp)
target_link_libraries(shipcore_tests PRIVATE ShipCore)

add_executable(shipcore_demo demo.cpp)
target_link_libraries(shipcore_demo PRIVATE ShipCore)

enable_testing()
add_test(NAME shipcore_tests COMMAND shipcore_tests)
