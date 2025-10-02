#include <iostream>
#include <csignal>
#include <atomic>
#include "HlsService.h"
#include <thread>
#include <chrono>
#include <string>

static std::atomic<bool> keepRunning(true);

void signal_handler(int)
{
    keepRunning = false;
}

int main()
{
    // Register signal handler for CTRL-C
    std::signal(SIGINT, signal_handler);

    const char *port = "8080";
    const char *docroot = ".";

    if (StartWebServer(port, docroot) != 0) {
        std::cerr << "Failed to start web server" << std::endl;
        return 1;
    }

    int servnum1 = StartStream("iap1");
    if (servnum1 < 0) {
        std::cerr << "Failed to start stream 'iap1'" << std::endl;
        StopWebServer();
        return 1;
    }

    int servnum2 = StartStream("iap2");
    if (servnum2 < 0) {
        std::cerr << "Failed to start stream 'iap2'" << std::endl;
        StopWebServer();
        return 2;
    }
    std::cout << "Service started. Press Enter or CTRL-C to stop..." << std::endl;

    // Wait for Enter or CTRL-C
    while (keepRunning) {
        if (std::cin.rdbuf()->in_avail() > 0) {
            std::string line;
            std::getline(std::cin, line);
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // Stop stream and web server
    StopStream(servnum1);
    StopStream(servnum2);
    StopWebServer();

    std::cout << "Service stopped." << std::endl;
    return 0;
}
