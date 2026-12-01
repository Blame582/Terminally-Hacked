#include "Tab.hpp"
#include <pty.h>
#include <utmp.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <cstdlib>
#include <cerrno>
#include <cstdio>
#include <cstring>

Tab::Tab(){}
Tab::~Tab(){
    if (ptyFd >= 0){
        close(ptyFd);
        ptyFd = -1;
    }
}

bool Tab::start(int columns_, int rows_){
    columns = columns_ > 0 ? columns_ : 80;
    rows = rows_ > 0 ? rows_ : 24;
    screenBuffer.assign(rows, std::string(columns, ' '));
    cursorXPosition = 0;
    cursorYPosition = 0;
    savedCursorX = 0;
    savedCursorY = 0;
    escapeSequence = false;
    escapeBuffer.clear();
    oscSequence = false;
    oscBuffer.clear();

    struct winsize size{};
    size.ws_col = columns;
    size.ws_row = rows;
    size.ws_xpixel = 0;
    size.ws_ypixel = 0;

    pid_t pid = forkpty(&ptyFd, nullptr, nullptr, &size);

    if (pid < 0){
        std::fprintf(stderr, "terminally-hacked: forkpty failed: %s\n", std::strerror(errno));
        ptyFd = -1;
        return false;
    }

    if (pid == 0){
        const char *shell = std::getenv("SHELL");
        if (!shell || !*shell)
            shell = "/bin/bash";

        setenv("TERM", "xterm-256color", 1);
        setenv("COLORTERM", "truecolor", 1);
        execl(shell, shell, "-i", nullptr);
        _exit(127);
    }

    int flags = fcntl(ptyFd, F_GETFL, 0);
    if (flags >= 0)
        fcntl(ptyFd, F_SETFL, flags | O_NONBLOCK);

    return true;
}

bool Tab::read(){
    if (ptyFd < 0)
        return false;

    char buffer[4096];
    bool changed = false;

    while (true){
        ssize_t count = ::read(ptyFd, buffer, sizeof(buffer));

        if (count > 0){
            changed = true;
            for (ssize_t i = 0; i < count; ++i)
                processByte(static_cast<unsigned char>(buffer[i]));
            continue;
        }

        if (count == 0){
            close(ptyFd);
            ptyFd = -1;
            return changed;
        }

        if (errno == EINTR)
            continue;

        if (errno == EAGAIN || errno == EWOULDBLOCK)
            break;

        break;
    }

    return changed;
}

void Tab::write(const char *data, size_t length){
    if (ptyFd < 0 || !data || length == 0)
        return;

    size_t written = 0;

    while (written < length){
        ssize_t result = ::write(ptyFd, data + written, length - written);

        if (result > 0){
            written += result;
            continue;
        }

        if (result < 0 && errno == EINTR)
            continue;

        break;
    }
}

void Tab::resize(int columns_, int rows_){
    columns = columns_ > 0 ? columns_ : 1;
    rows = rows_ > 0 ? rows_ : 1;

    std::vector<std::string> newBuffer(rows, std::string(columns, ' '));

    for (int y = 0; y < rows; ++y){
        if (y >= static_cast<int>(screenBuffer.size()))
            break;

        for (int x = 0; x < columns; ++x){
            if (x >= static_cast<int>(screenBuffer[y].size()))
                break;

            newBuffer[y][x] = screenBuffer[y][x];
        }
    }

    screenBuffer = std::move(newBuffer);

    if (cursorYPosition >= rows)
        cursorYPosition = rows - 1;

    if (cursorXPosition >= columns)
        cursorXPosition = columns - 1;

    if (ptyFd >= 0){
        struct winsize size{};
        size.ws_col = columns;
        size.ws_row = rows;
        size.ws_xpixel = 0;
        size.ws_ypixel = 0;
        ioctl(ptyFd, TIOCSWINSZ, &size);
    }
}

int Tab::fd() const{return ptyFd;}
const std::string &Tab::title() const{return tabTitle;}
const std::vector<std::string> &Tab::screen() const{return screenBuffer;}
int Tab::cursorX() const{return cursorXPosition;}
int Tab::cursorY() const{return cursorYPosition;}

void Tab::processByte(unsigned char byte){
    if (oscSequence){
        if (byte == 7){
            oscSequence = false;
            oscBuffer.clear();
            return;
        }

        if (byte == 27){
            oscSequence = false;
            oscBuffer.clear();
            escapeSequence = true;
            escapeBuffer.clear();
            return;
        }

        if (oscBuffer.size() < 256)
            oscBuffer += static_cast<char>(byte);

        return;
    }

    if (escapeSequence){
        if (escapeBuffer.empty()){
            if (byte == ']'){
                oscSequence = true;
                oscBuffer.clear();
                escapeSequence = false;
                return;
            }

            if (byte == '['){
                escapeBuffer = "[";
                return;
            }

            if (byte == '7'){
                savedCursorX = cursorXPosition;
                savedCursorY = cursorYPosition;
            }
            else if (byte == '8'){
                cursorXPosition = savedCursorX;
                cursorYPosition = savedCursorY;
                clampCursor();
            }
            else if (byte == 'c'){
                clearScreen();
                cursorXPosition = 0;
                cursorYPosition = 0;
            }

            escapeSequence = false;
            escapeBuffer.clear();
            return;
        }

        escapeBuffer += static_cast<char>(byte);

        if (byte >= 0x40 && byte <= 0x7e){
            handleEscapeSequence(escapeBuffer);
            escapeBuffer.clear();
            escapeSequence = false;
            return;
        }

        if (escapeBuffer.size() > 128){
            escapeBuffer.clear();
            escapeSequence = false;
        }

        return;
    }

    switch (byte){
    case 7:
        return;
    case 8:
        backspace();
        return;
    case 9:
        tab();
        return;
    case 10:
    case 11:
    case 12:
        newLine();
        return;
    case 13:
        carriageReturn();
        return;
    case 27:
        escapeSequence = true;
        escapeBuffer.clear();
        return;
    default:
        break;
    }

    if (byte >= 32 && byte != 127)
        putCharacter(byte);
}

void Tab::handleEscapeSequence(const std::string &sequence){
    if (sequence.empty())
        return;

    if (sequence.back() == 'A'){
        cursorYPosition -= parameter(sequence, 1);
        clampCursor();
        return;
    }

    if (sequence.back() == 'B'){
        cursorYPosition += parameter(sequence, 1);
        clampCursor();
        return;
    }

    if (sequence.back() == 'C'){
        cursorXPosition += parameter(sequence, 1);
        clampCursor();
        return;
    }

    if (sequence.back() == 'D'){
        cursorXPosition -= parameter(sequence, 1);
        clampCursor();
        return;
    }

    if (sequence.back() == 'G'){
        cursorXPosition = parameter(sequence, 1) - 1;
        clampCursor();
        return;
    }

    if (sequence.back() == 'H' || sequence.back() == 'f'){
        int row = 1;
        int column = 1;
        parsePosition(sequence, row, column);
        cursorYPosition = row - 1;
        cursorXPosition = column - 1;
        clampCursor();
        return;
    }

    if (sequence == "[2J"){
        clearScreen();
        return;
    }

    if (sequence == "[0J"){
        clearFromCursor();
        return;
    }

    if (sequence == "[1J"){
        clearToCursor();
        return;
    }

    if (sequence == "[K" || sequence == "[0K"){
        clearLineFromCursor();
        return;
    }

    if (sequence == "[1K"){
        clearLineToCursor();
        return;
    }

    if (sequence == "[2K"){
        clearLine();
        return;
    }

    if (sequence.back() == 'm')
        return;

    if (sequence == "[s"){
        savedCursorX = cursorXPosition;
        savedCursorY = cursorYPosition;
        return;
    }

    if (sequence == "[u"){
        cursorXPosition = savedCursorX;
        cursorYPosition = savedCursorY;
        clampCursor();
        return;
    }

    if (sequence == "[?25h" || sequence == "[?25l")
        return;

    if (sequence.back() == '@' || sequence.back() == 'P')
        return;

    if (sequence.back() == 'S' || sequence.back() == 'T')
        return;
}

void Tab::putCharacter(unsigned char byte){
    if (cursorYPosition < 0 || cursorYPosition >= rows)
        return;

    if (cursorXPosition >= columns){
        cursorXPosition = 0;
        newLine();
    }

    screenBuffer[cursorYPosition][cursorXPosition] = static_cast<char>(byte);
    ++cursorXPosition;
}

void Tab::newLine(){
    ++cursorYPosition;

    if (cursorYPosition < rows)
        return;

    for (int y = 1; y < rows; ++y)
        screenBuffer[y - 1] = screenBuffer[y];

    screenBuffer[rows - 1].assign(columns, ' ');
    cursorYPosition = rows - 1;
}

void Tab::carriageReturn(){cursorXPosition = 0;}

void Tab::backspace(){
    if (cursorXPosition > 0)
        --cursorXPosition;
}

void Tab::tab(){
    int next = ((cursorXPosition / 8) + 1) * 8;

    if (next >= columns){
        cursorXPosition = 0;
        newLine();
        return;
    }

    cursorXPosition = next;
}

void Tab::clampCursor(){
    if (columns < 1)
        columns = 1;

    if (rows < 1)
        rows = 1;

    if (cursorXPosition < 0)
        cursorXPosition = 0;

    if (cursorYPosition < 0)
        cursorYPosition = 0;

    if (cursorXPosition >= columns)
        cursorXPosition = columns - 1;

    if (cursorYPosition >= rows)
        cursorYPosition = rows - 1;
}

void Tab::clearScreen(){
    for (auto &line : screenBuffer)
        line.assign(columns, ' ');
}

void Tab::clearFromCursor(){
    for (int y = cursorYPosition; y < rows; ++y){
        int start = y == cursorYPosition ? cursorXPosition : 0;
        for (int x = start; x < columns; ++x)
            screenBuffer[y][x] = ' ';
    }
}

void Tab::clearToCursor(){
    for (int y = 0; y <= cursorYPosition; ++y){
        int end = y == cursorYPosition ? cursorXPosition : columns - 1;
        for (int x = 0; x <= end; ++x)
            screenBuffer[y][x] = ' ';
    }
}

void Tab::clearLineFromCursor(){
    if (cursorYPosition < 0 || cursorYPosition >= rows)
        return;

    for (int x = cursorXPosition; x < columns; ++x)
        screenBuffer[cursorYPosition][x] = ' ';
}

void Tab::clearLineToCursor(){
    if (cursorYPosition < 0 || cursorYPosition >= rows)
        return;

    for (int x = 0; x <= cursorXPosition && x < columns; ++x)
        screenBuffer[cursorYPosition][x] = ' ';
}

void Tab::clearLine(){
    if (cursorYPosition < 0 || cursorYPosition >= rows)
        return;

    screenBuffer[cursorYPosition].assign(columns, ' ');
}

int Tab::parameter(const std::string &sequence, int defaultValue) const{
    if (sequence.size() < 2)
        return defaultValue;

    std::string value = sequence.substr(1, sequence.size() - 2);

    if (!value.empty() && value[0] == '?')
        value.erase(0, 1);

    if (value.empty())
        return defaultValue;

    size_t separator = value.find(';');

    if (separator != std::string::npos)
        value.erase(separator);

    if (value.empty())
        return defaultValue;

    char *end = nullptr;
    long number = std::strtol(value.c_str(), &end, 10);

    if (end == value.c_str() || number < 1)
        return defaultValue;

    return static_cast<int>(number);
}

void Tab::parsePosition(const std::string &sequence, int &row, int &column) const{
    if (sequence.size() < 2)
        return;

    std::string value = sequence.substr(1, sequence.size() - 2);

    if (!value.empty() && value[0] == '?')
        value.erase(0, 1);

    size_t separator = value.find(';');

    if (separator == std::string::npos){
        row = parameter(sequence, 1);
        column = 1;
        return;
    }

    std::string rowText = value.substr(0, separator);
    std::string columnText = value.substr(separator + 1);

    if (!rowText.empty()){
        row = std::atoi(rowText.c_str());
        if (row < 1)
            row = 1;
    }

    if (!columnText.empty()){
        column = std::atoi(columnText.c_str());
        if (column < 1)
            column = 1;
    }
}
