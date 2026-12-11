#include "serial.hpp"
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <port_name>" << std::endl;
        return 1;
    }

    if (!open_port(argv[1])) {
        std::cerr << "Failed to open port " << argv[1] << std::endl;
        return 1;
    }

    std::cout << "Waiting for data..." << std::endl;

    char buf[256];
    for (;;) {
        int n = read_port(buf, sizeof(buf));
        if (n < 0) {
            std::cerr << "Port error" << std::endl;
            break;
        }
        if (n > 0) {
            std::cout.write(buf, n);
            std::cout.flush();
        }
    }

    close_port();
    return 0;
}