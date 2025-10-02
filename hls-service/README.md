# HLS Service

This project provides a cross-platform C++ library for creating HLS streams using GStreamer.

## Building

### Prerequisites

- CMake 3.15 or later
- GStreamer 1.0
- A C++17 compatible compiler (e.g., GCC, MSVC)

### Windows

1.  Install GStreamer for Windows from the official website.
2.  Make sure to select the MSVC 2022 development components during installation.
3.  Open a command prompt and navigate to the project's root directory.
4.  Run the following commands:

    ```bash
    mkdir build
    cd build
    cmake .. -G "Visual Studio 17 2022" -A x64
    cmake --build .
    ```

### Linux (Debian)

1.  Install the required dependencies:

    ```bash
    sudo apt-get update
    sudo apt-get install build-essential cmake libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev
    ```

2.  Open a terminal and navigate to the project's root directory.
3.  Run the following commands:

    ```bash
    mkdir build
    cd build
    cmake ..
    cmake --build .
    ```

## Testing

1.  After building the project, you will find the shared library in the `build/lib` directory.
2.  You can use a separate application to load the shared library and call the exported functions.
3.  Start the web server by calling `StartWebServer` with a port and document root.
4.  Start a new HLS stream by calling `StartStream` with a unique URI.
5.  You can then access the HLS stream at `http://localhost:<port>/<uri>/playlist.m3u8`.
6.  Stop a stream by calling `StopStream` with the stream's ID.
7.  Stop the web server by calling `StopWebServer`.
