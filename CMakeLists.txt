cmake_minimum_required(VERSION 3.10)
project(MinimizeMakespanLabeling)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/Project/src)
include_directories(${CMAKE_SOURCE_DIR}/Project/solver)

# Source files
set(SOURCES
    Project/src/mml_encoder.cpp
)

set(HEADERS
    Project/src/mml_encoder.h
    Project/src/global_data.h
)

# Add subdirectories
add_subdirectory(Project/src)
add_subdirectory(Project/solver)

# Create executable
add_executable(mml_solver ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(mml_solver PRIVATE cadical_lib)
