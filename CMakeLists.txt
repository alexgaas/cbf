cmake_minimum_required(VERSION 3.10)
project(cbf)

set(CMAKE_CXX_STANDARD 17)

# Set output directories
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Set Poco installation path (Homebrew on macOS)
if(APPLE)
    set(CMAKE_PREFIX_PATH "/opt/homebrew;${CMAKE_PREFIX_PATH}")
    include_directories(/opt/homebrew/include)
endif()

# Add library subdirectory
add_subdirectory(lib)

# Create executable
add_executable(cbf_app main.cpp)
target_link_libraries(cbf_app PRIVATE cbf)