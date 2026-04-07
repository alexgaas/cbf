# Library CMakeLists.txt for cbf

# Create library target (header-only)
add_library(cbf INTERFACE)

# Set include directories for the library
target_include_directories(cbf INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Add header file as source for IDE recognition
target_sources(cbf INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
    FILES cbf.h
)

# Create shared library for Python wrapper
add_library(cbf_shared SHARED cbf_wrapper.cpp)
target_include_directories(cbf_shared PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Set output directory for shared library
set_target_properties(cbf_shared PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
    PREFIX ""
)
