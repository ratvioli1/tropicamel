#include "Tropicamel.h"

#include <fcntl.h>
#include <iostream>
#include <poll.h>
#include <string>
#include <termios.h>
#include <unistd.h>

namespace {
goo::Result openSerial(const char* path, s32& fd) {
    fd = open(path, O_RDWR | O_NOCTTY);
    if (fd < 0)
        return goo::Result::OpenFailed;

    termios settings{};
    if (tcgetattr(fd, &settings) < 0) {
        close(fd);
        fd = -1;
        return goo::Result::ConfigureFailed;
    }

    cfmakeraw(&settings);
    if (cfsetispeed(&settings, B115200) < 0 || cfsetospeed(&settings, B115200) < 0) {
        close(fd);
        fd = -1;
        return goo::Result::ConfigureFailed;
    }
    settings.c_cflag |= CLOCAL | CREAD;
    settings.c_cflag &= ~CSTOPB;
    settings.c_cflag &= ~CRTSCTS;

    if (tcsetattr(fd, TCSANOW, &settings) < 0) {
        close(fd);
        fd = -1;
        return goo::Result::ConfigureFailed;
    }

    return goo::Result::Ok;
}

goo::Result sendLine(s32 fd, const std::string& line) {
    std::string data = line + '\n';
    size_t offset    = 0;

    while (offset < data.size()) {
        ssize_t count = write(fd, data.data() + offset, data.size() - offset);
        if (count <= 0)
            return goo::Result::WriteFailed;

        offset += static_cast<size_t>(count);
    }

    return goo::Result::Ok;
}

goo::Result publish(const Tropicamel& game, s32 panel) {
    std::string payload = game.screenPayload();
    std::cout << payload << std::endl;

    if (!std::cout)
        return goo::Result::WriteFailed;

    if (panel >= 0)
        return sendLine(panel, payload);

    return goo::Result::Ok;
}

goo::Result handleCommand(Tropicamel& game, std::string_view line, bool& changed) {
    // Maybe cleaner as a switch case?
    if (line == "press") {
        changed = game.pressTurnButton();
    } else if (line == "ack") {
        changed = game.acknowledgeDesync();
    } else if (line == "ready") {
        changed = game.handleScreen("READY");
    }  // "START 2", "START 3", "START 4". Minimum amount of players is 2.
    else if (line.size() == 7 && line.substr(0, 6) == "start " && line[6] >= '2' &&
             line[6] <= '4') {
        char payload[] = "START 2";
        payload[6]     = line[6];
        changed        = game.handleScreen(payload);
    } else if (line.substr(0, 5) == "hall ") {
        size_t separator = line.find(' ', 5);
        if (separator == std::string_view::npos || separator + 2 != line.size() ||
            (line.back() != '0' && line.back() != '1')) {
            return goo::Result::InvalidArgument;
        }
        changed = game.setHall(line.substr(5, separator - 5), line.back() == '1');
    } else {
        return goo::Result::InvalidArgument;
    }
    return goo::Result::Ok;
}
}  // namespace

s32 main(s32 argc, char** argv) {
    bool sim               = false;
    const char* panelPath  = "/dev/ttyUSB0";
    const char* buttonPath = nullptr;
    const char* boardPath  = TROPICAMEL_BOARD_PATH;

    for (s32 i = 1; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (arg == "--sim") {
            sim = true;
        } else if ((arg == "--panel" || arg == "--button" || arg == "--board") && i + 1 < argc) {
            const char* value = argv[++i];
            if (arg == "--panel")
                panelPath = value;
            else if (arg == "--button")
                buttonPath = value;
            else
                boardPath = value;
        } else {
            std::cerr << "Usage: tropicamel [--sim] [--panel tty] [--button tty] [--board csv]\n";
            return 1;
        }
    }

    Tropicamel game;
    if (goo::hasError(game.loadBoard(boardPath))) {
        std::cerr << "Cannot load board: " << boardPath << '\n';
        return 1;
    }

    s32 panel  = -1;
    s32 button = -1;
    if (!sim && goo::hasError(openSerial(panelPath, panel))) {
        std::cerr << "Cannot open or configure panel: " << panelPath << '\n';
        return 1;
    }

    if (buttonPath && goo::hasError(openSerial(buttonPath, button))) {
        std::cerr << "Cannot open or configure button: " << buttonPath << '\n';
        if (panel >= 0)
            close(panel);
        return 1;
    }
    std::cout << "Commands: [start <2-4>], [press], [hall <ID> <0,1>], [ack], [ready], [quit]\n";
    goo::Result status = publish(game, panel);
    pollfd fds[3]      = {{STDIN_FILENO, POLLIN, 0}, {panel, POLLIN, 0}, {button, POLLIN, 0}};

    std::string buffers[3];
    bool running = !goo::hasError(status);
    while (running) {
        s32 result = poll(fds, 3, -1);
        if (result < 0) {
            status = goo::Result::ReadFailed;
            break;
        }

        for (s32 i = 0; i < 3 && running; ++i) {
            if (fds[i].fd < 0 || !(fds[i].revents & (POLLIN | POLLHUP | POLLERR | POLLNVAL)))
                continue;
            char data[512];
            ssize_t count = read(fds[i].fd, data, sizeof(data));
            if (count < 0) {
                status  = goo::Result::ReadFailed;
                running = false;
                break;
            }

            if (count == 0) {
                if (i == 0) {
                    fds[i].fd = -1;
                    if (sim && button < 0)
                        running = false;
                } else {
                    status  = goo::Result::ReadFailed;
                    running = false;
                }
                continue;
            }

            buffers[i].append(data, static_cast<size_t>(count));
            size_t end;
            while ((end = buffers[i].find('\n')) != std::string::npos) {
                std::string line = buffers[i].substr(0, end);
                buffers[i].erase(0, end + 1);
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();

                bool changed = false;
                if (i == 1) {
                    changed = game.handleScreen(line);
                } else if (i == 2) {
                    if (line == "Pressed")
                        changed = game.pressTurnButton();
                } else {
                    if (line == "quit") {
                        running = false;
                        break;
                    }
                    if (goo::hasError(handleCommand(game, line, changed)))
                        std::cerr << "Invalid command: " << line << '\n';
                }

                if (changed) {
                    status = publish(game, panel);
                    if (goo::hasError(status)) {
                        running = false;
                        break;
                    }
                }
            }
        }
    }

    if (panel >= 0)
        close(panel);

    if (button >= 0)
        close(button);

    if (goo::hasError(status)) {
        std::cerr << "Error\n";
        return 1;
    }
    return 0;
}
