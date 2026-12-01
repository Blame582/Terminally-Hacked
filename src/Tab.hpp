#ifndef TAB_HPP
#define TAB_HPP

#include <cstddef>
#include <string>
#include <vector>

class Tab
{
public:
    Tab();
    ~Tab();

    bool start(int columns, int rows);
    bool read();
    void write(const char *data, size_t length);
    void resize(int columns, int rows);

    int fd() const;

    const std::string &title() const;
    const std::vector<std::string> &screen() const;

    int cursorX() const;
    int cursorY() const;

private:
    void processByte(unsigned char byte);
    void handleEscapeSequence(const std::string &sequence);

    void putCharacter(unsigned char byte);
    void newLine();
    void carriageReturn();
    void backspace();
    void tab();

    void clampCursor();

    void clearScreen();
    void clearFromCursor();
    void clearToCursor();
    void clearLineFromCursor();
    void clearLineToCursor();
    void clearLine();

    int parameter(
        const std::string &sequence,
        int defaultValue
    ) const;

    void parsePosition(
        const std::string &sequence,
        int &row,
        int &column
    ) const;

private:
    int ptyFd = -1;

    int columns = 80;
    int rows = 24;

    std::vector<std::string> screenBuffer;

    int cursorXPosition = 0;
    int cursorYPosition = 0;

    int savedCursorX = 0;
    int savedCursorY = 0;

    bool escapeSequence = false;
    std::string escapeBuffer;

    bool oscSequence = false;
    std::string oscBuffer;
    
    std::string tabTitle = "Terminal";
};

#endif
