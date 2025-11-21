cmake_minimum_required(VERSION 3.22)
project(client CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED true)

include_directories(
    ${PROJECT_SOURCE_DIR}/inc
    ${PROJECT_SOURCE_DIR}/src
)

file(GLOB all_SRCS
    "${PROJECT_SOURCE_DIR}/inc/*.h"
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/*.hpp"
)

# Find OpenCV
find_package(OpenCV REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZBAR REQUIRED zbar)

# Include OpenCV directories
include_directories(
    ${OpenCV_INCLUDE_DIRS}
    ${ZBAR_INCLUDE_DIRS}
)

# Add executable
add_executable(client ${all_SRCS})

# Link OpenCV libraries and filesystem
target_link_libraries(client 
    ${OpenCV_LIBRARIES}
    ${ZBAR_LIBRARIES}   
    stdc++fs
)