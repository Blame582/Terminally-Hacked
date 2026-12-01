#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <X11/Xlib.h>
#include <X11/Xft/Xft.h>

#include <string>

class Renderer
{
public:
    Renderer(
        Display *display,
        int screen,
        Window window,
        const std::string &fontName,
        int fontSize
    );

    ~Renderer();

    bool initialize();

    void clear();

    void fill(
        unsigned long color,
        int x,
        int y,
        unsigned int width,
        unsigned int height
    );

    void text(
        const std::string &text,
        int x,
        int y
    );

    void text(
        const char *text,
        int length,
        int x,
        int y
    );

    void line(
        unsigned long color,
        int x1,
        int y1,
        int x2,
        int y2
    );

    int fontWidth() const;
    int fontHeight() const;

    XftFont *font() const;

    XftColor &foreground();

private:
    Display *display = nullptr;
    int screen = 0;
    Window window = 0;

    Visual *visual = nullptr;
    Colormap colormap = 0;

    XftDraw *draw = nullptr;
    XftFont *xftFont = nullptr;

    XftColor foregroundColor{};

    std::string fontName;
    int fontSize = 14;

};

#endif
