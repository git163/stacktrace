cmake_minimum_required(VERSION 3.10)
project(HelloWorld)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_definitions(-DBOOST_STACKTRACE_GNU_SOURCE_NOT_REQUIRED)

set(BOOST_ROOT /opt/homebrew)
find_package(Boost REQUIRED)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(hello src/main.cpp src/exception_handler.cpp)

target_include_directories(hello PRIVATE ${Boost_INCLUDE_DIRS})
