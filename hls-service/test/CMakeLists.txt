cmake_minimum_required(VERSION 3.15)

project(test_hls_service)

add_executable(test-hls-service main.cpp)

# Include the hls-service headers
target_include_directories(test-hls-service PRIVATE ${CMAKE_SOURCE_DIR}/include)

# Link against the HlsService library built in the parent directory
target_link_libraries(test-hls-service PRIVATE HlsService pthread)

set_target_properties(test-hls-service PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
