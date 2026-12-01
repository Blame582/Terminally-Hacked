#include "Menu.hpp"
#include "Renderer.hpp"

#include <string>


Menu::Menu()
{
}


void Menu::draw(
    Renderer &renderer,
    int width
)
{
    renderer.fill(
        0x181818,
        0,
        0,
        width,
        HEIGHT
    );


    renderer.text(
        "File",
        10,
        19
    );

    renderer.text(
        "Edit",
        55,
        19
    );

    renderer.text(
        "View",
        100,
        19
    );

    renderer.text(
        "Tabs",
        150,
        19
    );

    renderer.text(
        "Help",
        205,
        19
    );
}


bool Menu::click(
    int x,
    int y
)
{
    if (y < 0 || y >= HEIGHT)
        return false;

    (void)x;

    return true;
}
