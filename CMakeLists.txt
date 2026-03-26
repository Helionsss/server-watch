cmake_minimum_required(VERSION 3.20)
project(ServerWatch VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -Werror")

include(FetchContent)

FetchContent_Declare(
    Boost
    URL https://sourceforge.net/projects/boost/files/boost/1.84.0/boost_1_84_0.tar.gz/download
)
FetchContent_MakeAvailable(Boost)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()

include_directories(${CMAKE_SOURCE_DIR}/include)

file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "include/*.hpp")

add_library(serverwatch_lib ${SOURCES} ${HEADERS})
target_include_directories(serverwatch_lib PUBLIC ${CMAKE_SOURCE_DIR}/include ${boost_SOURCE_DIR})
target_link_libraries(serverwatch_lib PUBLIC pthread)

file(GLOB_RECURSE TEST_SOURCES "tests/*.cpp")
add_executable(serverwatch_tests ${TEST_SOURCES})
target_link_libraries(serverwatch_tests PRIVATE serverwatch_lib gtest_main gmock_main pthread)

include(GoogleTest)
gtest_discover_tests(serverwatch_tests)

add_executable(serverwatch_main main.cpp)
target_link_libraries(serverwatch_main PRIVATE serverwatch_lib pthread)
