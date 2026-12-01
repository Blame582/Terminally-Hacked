#ifndef MENU_HPP
#define MENU_HPP

#include <X11/Xlib.h>

class Renderer;

class Menu
{
public:
    Menu();

    void draw(
        Renderer &renderer,
        int width
    );

    bool click(
        int x,
        int y
    );

private:
    static constexpr int HEIGHT = 28;
};

#endif
