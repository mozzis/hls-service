cmake_minimum_required(VERSION 3.15)
project(HlsService)

# Set C++ standard to 17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find GStreamer
find_package(PkgConfig REQUIRED)
pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0>=1.0)
include_directories(${GSTREAMER_INCLUDE_DIRS})
link_directories(${GSTREAMER_LIBRARY_DIRS})
add_definitions(${GSTREAMER_CFLAGS_OTHER})

# Add the source files
add_library(HlsService SHARED src/HlsService.cpp src/WebServer.cpp)

# Link against GStreamer libraries
# Add civetweb: prefer prebuilt static library created in lib/civetweb/output/build/src
set(CIVETWEB_PREBUILT1 "${CMAKE_SOURCE_DIR}/lib/civetweb/output/build/src/libcivetweb.a")
set(CIVETWEB_PREBUILT2 "${CMAKE_SOURCE_DIR}/lib/civetweb/build-pic/src/libcivetweb.a")
set(CIVETWEB_PREBUILT "")
if(EXISTS ${CIVETWEB_PREBUILT2})
	set(CIVETWEB_PREBUILT ${CIVETWEB_PREBUILT2})
elseif(EXISTS ${CIVETWEB_PREBUILT1})
	set(CIVETWEB_PREBUILT ${CIVETWEB_PREBUILT1})
endif()
if(EXISTS ${CIVETWEB_PREBUILT})
	message(STATUS "Using prebuilt civetweb library: ${CIVETWEB_PREBUILT}")
	include_directories(${CMAKE_SOURCE_DIR}/lib/civetweb/include)
	target_link_libraries(HlsService ${GSTREAMER_LIBRARIES} ${CIVETWEB_PREBUILT})
else()
	message(STATUS "Building civetweb from source (add_subdirectory(lib/civetweb))")
	add_subdirectory(lib/civetweb)
	include_directories(lib/civetweb/include)
	target_link_libraries(HlsService ${GSTREAMER_LIBRARIES} civetweb)
endif()

# Define the output directory for the shared library
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Add test executable
add_subdirectory(test)
