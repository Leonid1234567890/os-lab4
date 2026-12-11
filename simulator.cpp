#include "serial.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <locale>
#include <thread>
#include <chrono>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <port_name>" << std::endl;
        return 1;
    }

    if (!open_port(argv[1])) {
        std::cerr << "Failed to open port " << argv[1] << std::endl;
        return 1;
    }

    for (int i = 0; i < 20; ++i) {
        double value = 20.0 + (i % 5) * 0.5;
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::fixed << std::setprecision(2) << value << "\n";
        std::string msg = out.str();
        
        if (!write_all(msg.data(), static_cast<int>(msg.size()))) {
            std::cerr << "Write error" << std::endl;
            break;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    close_port();
    return 0;
}