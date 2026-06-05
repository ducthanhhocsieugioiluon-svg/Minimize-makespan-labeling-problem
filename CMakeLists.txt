cmake_minimum_required(VERSION 3.15)
project(MinimizeMakespanLabeling)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Platform-specific settings
if(MSVC)
    # Visual Studio
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4 /O2")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /Zi")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2")
else()
    # GCC/Clang (Linux, MinGW)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/Project/src)
include_directories(${CMAKE_SOURCE_DIR}/Project/solver)

# Collect source files from Project/src
file(GLOB_RECURSE SRC_FILES 
    "${CMAKE_SOURCE_DIR}/Project/src/*.cpp"
    "${CMAKE_SOURCE_DIR}/Project/src/*.h"
)

# Create executable
add_executable(mml_solver ${SRC_FILES})

# Set output directory
set_target_properties(mml_solver PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# Optional: Add subdirectories if they have CMakeLists.txt
if(EXISTS "${CMAKE_SOURCE_DIR}/Project/solver/CMakeLists.txt")
    add_subdirectory(Project/solver)
    target_link_libraries(mml_solver PRIVATE cadical_lib)
endif()
