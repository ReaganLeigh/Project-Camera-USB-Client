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

# Include OpenCV directories
include_directories(${OpenCV_INCLUDE_DIRS})

# Add executable
add_executable(client 
    src/client.cpp                
    src/clientFunc.cpp      
    src/clientDisplayManager.cpp
    src/clientNetworkManager.cpp
    src/clientResolutionManager.cpp
    src/clientImageManager.cpp
)
# Link OpenCV libraries and filesystem
target_link_libraries(client 
    ${OpenCV_LIBRARIES}
    stdc++fs
)