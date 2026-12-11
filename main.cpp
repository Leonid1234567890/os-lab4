#include "serial.hpp"
#include <iostream>
#include <string>
#include <sstream>
#include <locale>
#include <cmath>
#include <chrono>
#include <map>
#include <fstream>
#include <iomanip>
#include <cstdio>
#include <csignal>

struct Aggregate {
    double sum = 0;
    long long count = 0;
    void add(double x) { sum += x; ++count; }
    double mean() const { return count > 0 ? sum / count : 0; }
};

std::map<long long, Aggregate> hours;
std::map<long long, Aggregate> days;
std::string tail;
bool dropping = false;
std::ofstream raw_file;
bool stop_flag = false;

void on_sigint(int) { stop_flag = true; }

bool parse_number(const std::string& line, double& value) {
    std::istringstream in(line);
    in.imbue(std::locale::classic());
    if (!(in >> value) || !std::isfinite(value)) return false;
    in >> std::ws;
    return in.eof();
}

void on_measurement(double value) {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    long long hour = (t / 3600) * 3600;
    long long day = (t / 86400) * 86400;

    hours[hour].add(value);
    days[day].add(value);

    if (raw_file.is_open()) {
        raw_file << t << "," << value << "\n";
        raw_file.flush();
    }
}

void feed(const char* buf, int n) {
    for (int i = 0; i < n; ++i) {
        char c = buf[i];
        if (c == '\n') {
            if (!dropping) {
                if (!tail.empty() && tail.back() == '\r') tail.pop_back();
                double value;
                if (parse_number(tail, value)) on_measurement(value);
            }
            tail.clear();
            dropping = false;
        } else if (!dropping) {
            if (tail.size() < 64) {
                tail += c;
            } else {
                tail.clear();
                dropping = true;
            }
        }
    }
}

void save_periods() {
    std::ofstream hourly("hourly.csv", std::ios::app);
    for (auto& [k, a] : hours) {
        hourly << k << "," << a.count << "," << a.mean() << "\n";
    }
    hours.clear();

    std::ofstream daily("daily.csv", std::ios::app);
    for (auto& [k, a] : days) {
        daily << k << "," << a.count << "," << a.mean() << "\n";
    }
    days.clear();
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <port_name>" << std::endl;
        return 1;
    }

    signal(SIGINT, on_sigint);

    raw_file.open("raw.csv", std::ios::app);
    if (!raw_file.is_open()) {
        std::cerr << "Failed to open raw.csv" << std::endl;
        return 1;
    }
    raw_file.imbue(std::locale::classic());
    raw_file << std::fixed << std::setprecision(2);

    if (!open_port(argv[1])) {
        std::cerr << "Failed to open port " << argv[1] << std::endl;
        return 1;
    }

    std::cout << "Waiting for data (Ctrl+C to stop)..." << std::endl;

    char buf[256];
    while (!stop_flag) {
        int n = read_port(buf, sizeof(buf));
        if (n < 0) {
            std::cerr << "Port error" << std::endl;
            break;
        }
        if (n > 0) {
            feed(buf, n);
        }
    }

    save_periods();
    close_port();
    raw_file.close();
    return 0;
}