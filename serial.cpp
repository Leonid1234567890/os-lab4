#include "serial.hpp"
#include <iostream>

#ifdef _WIN32
#include <windows.h>

static HANDLE port = INVALID_HANDLE_VALUE;

bool open_port(const std::string& name) {
    std::string path = "\\\\.\\" + name;
    port = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (port == INVALID_HANDLE_VALUE) return false;

    DCB dcb{};
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(port, &dcb)) { close_port(); return false; }

    dcb.BaudRate = CBR_9600;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDsrSensitivity = FALSE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;
    dcb.fRtsControl = RTS_CONTROL_DISABLE;
    dcb.fDtrControl = DTR_CONTROL_DISABLE;
    dcb.fNull = FALSE;
    dcb.fAbortOnError = FALSE;

    if (!SetCommState(port, &dcb)) { close_port(); return false; }

    COMMTIMEOUTS tm{};
    tm.ReadIntervalTimeout = MAXWORD;
    tm.ReadTotalTimeoutConstant = 200;
    tm.WriteTotalTimeoutConstant = 1000;
    if (!SetCommTimeouts(port, &tm)) { close_port(); return false; }

    return true;
}

int read_port(char* buf, int capacity) {
    DWORD n = 0;
    if (!ReadFile(port, buf, capacity, &n, nullptr)) return -1;
    return static_cast<int>(n);
}

bool write_all(const char* buf, int size) {
    DWORD written = 0;
    int offset = 0;
    while (offset < size) {
        if (!WriteFile(port, buf + offset, size - offset, &written, nullptr)) return false;
        if (written == 0) return false;
        offset += written;
    }
    return true;
}

void close_port() {
    if (port != INVALID_HANDLE_VALUE) {
        CloseHandle(port);
        port = INVALID_HANDLE_VALUE;
    }
}

#else
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <poll.h>
#include <cerrno>
#include <cstring>

static int fd = -1;

bool open_port(const std::string& name) {
    fd = open(name.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) return false;

    termios tty{};
    if (tcgetattr(fd, &tty) != 0) { close_port(); return false; }

    cfmakeraw(&tty);
    cfsetispeed(&tty, B9600);
    cfsetospeed(&tty, B9600);
    tty.c_cflag &= ~(CSIZE | PARENB | CSTOPB);
    tty.c_cflag |= CS8 | CLOCAL | CREAD;
#ifdef CRTSCTS
    tty.c_cflag &= ~CRTSCTS;
#endif
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 0;

    if (tcsetattr(fd, TCSANOW, &tty) != 0) { close_port(); return false; }
    return true;
}

int read_port(char* buf, int capacity) {
    pollfd item{fd, POLLIN, 0};
    int r = poll(&item, 1, 200);
    if (r < 0) return (errno == EINTR) ? 0 : -1;
    if (r == 0) return 0;
    if (item.revents & (POLLERR | POLLHUP | POLLNVAL)) return -1;
    if (!(item.revents & POLLIN)) return 0;

    ssize_t n = read(fd, buf, capacity);
    if (n < 0 && (errno == EAGAIN || errno == EINTR)) return 0;
    return static_cast<int>(n);
}

bool write_all(const char* buf, int size) {
    int offset = 0;
    while (offset < size) {
        ssize_t n = write(fd, buf + offset, size - offset);
        if (n < 0) {
            if (errno == EINTR) continue;
            if (errno == EAGAIN) {
                pollfd item{fd, POLLOUT, 0};
                poll(&item, 1, 1000);
                continue;
            }
            return false;
        }
        if (n == 0) return false;
        offset += n;
    }
    return true;
}

void close_port() {
    if (fd >= 0) {
        close(fd);
        fd = -1;
    }
}
#endif