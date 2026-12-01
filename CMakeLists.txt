cmake_minimum_required(VERSION 3.21)
project(Base64Lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Статична бібліотека
add_library(Base64Lib STATIC
    src/Base64Codec.cpp
)
target_include_directories(Base64Lib
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Демонстраційна програма
add_executable(Base64Demo demo/main.cpp)
target_link_libraries(Base64Demo PRIVATE Base64Lib)

# Демонстрація некоректних підходів до винятків
add_executable(AntipatternDemo antipattern/main.cpp)

# Google Test
find_package(GTest CONFIG REQUIRED)
enable_testing()

add_executable(Base64Tests tests/Base64Tests.cpp)
target_link_libraries(Base64Tests PRIVATE Base64Lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(Base64Tests)
