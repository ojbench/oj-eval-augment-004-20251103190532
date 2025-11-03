cmake_minimum_required(VERSION 3.10)
project(bookstore_oj_004 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optimize for speed
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(code main.cpp)

# Prevents extremely slow static linking on some environments
# target_link_options(code PRIVATE -static-libstdc++ -static-libgcc)

