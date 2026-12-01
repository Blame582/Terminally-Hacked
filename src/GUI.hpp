#ifndef GUI_HPP
#define GUI_HPP

#include <X11/Xlib.h>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class Renderer;
class Config;
class Menu;
class Tab;

class GUI
{
public:
    enum class EventType
    {
        NoEvent,
        Quit,
        Key,
        MousePress,
        MouseRelease,
        MouseMotion,
        Resize,
        Paste
    };

    struct Event
    {
        EventType type = EventType::NoEvent;

        char data[4096]{};
        int length = 0;

        int tab = -1;

        int columns = 80;
        int rows = 24;

        unsigned int button = 0;
        int x = 0;
        int y = 0;

        bool newTab = false;
        bool closeTab = false;
        bool nextTab = false;
        bool previousTab = false;
    };

    GUI();
    ~GUI();

    bool initialize();
    void shutdown();

    bool nextEvent(Event &event);

    void draw(
        const std::vector<std::unique_ptr<Tab>> &tabs,
        size_t activeTab
    );

    void requestRedraw();

    bool shouldQuit() const;

    Display *display() const;
    Window window() const;

    int width() const;
    int height() const;

    int columns() const;
    int rows() const;

    int cellWidth() const;
    int cellHeight() const;

private:
    bool openDisplay();
    bool createWindow();

    void handleEvent(
        const XEvent &event,
        Event &result
    );

    void handleKey(
        const XKeyEvent &event,
        Event &result
    );

    void handleButton(
        const XButtonEvent &event,
        Event &result
    );

    void handleButtonRelease(
        const XButtonEvent &event,
        Event &result
    );

    void handleMotion(
        const XMotionEvent &event,
        Event &result
    );

    void handleConfigure(
        const XConfigureEvent &event,
        Event &result
    );

    void drawTabs(
        const std::vector<std::unique_ptr<Tab>> &tabs,
        size_t activeTab
    );

    void drawTerminal(const Tab &tab);
    void drawContextMenu();

    void updateGeometry();

    Display *display_ = nullptr;
    int screen_ = 0;
    Window window_ = 0;

    Atom wmDelete_ = 0;

    int width_ = 1000;
    int height_ = 650;

    int columns_ = 80;
    int rows_ = 24;

    int cellWidth_ = 10;
    int cellHeight_ = 20;

    bool quit_ = false;
    bool redraw_ = true;

    bool contextMenu_ = false;

    int menuX_ = 0;
    int menuY_ = 0;

    std::unique_ptr<Renderer> renderer;
    std::unique_ptr<Config> config;
    std::unique_ptr<Menu> menu;
};

#endif