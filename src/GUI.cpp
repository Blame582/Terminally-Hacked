#include "GUI.hpp"

#include "Renderer.hpp"
#include "Config.hpp"
#include "Menu.hpp"
#include "Tab.hpp"

#include <X11/keysym.h>

#include <cstdio>
#include <cstring>

GUI::GUI()
{
}

GUI::~GUI()
{
    shutdown();
}

bool GUI::initialize()
{
    config = std::make_unique<Config>();
    menu = std::make_unique<Menu>();

    if (!openDisplay())
        return false;

    if (!createWindow())
        return false;

    renderer = std::make_unique<Renderer>(
        display_,
        screen_,
        window_,
        config->font(),
        config->fontSize()
    );

    if (!renderer->initialize())
    {
        std::fprintf(
            stderr,
            "terminally-hacked: unable to load font\n"
        );

        return false;
    }

    cellWidth_ = renderer->fontWidth();
    cellHeight_ = renderer->fontHeight();

    if (cellWidth_ <= 0)
        cellWidth_ = 10;

    if (cellHeight_ <= 0)
        cellHeight_ = 20;

    updateGeometry();

    redraw_ = true;

    return true;
}

bool GUI::openDisplay()
{
    display_ = XOpenDisplay(nullptr);

    if (!display_)
    {
        std::fprintf(
            stderr,
            "terminally-hacked: unable to open X display\n"
        );

        return false;
    }

    screen_ = DefaultScreen(display_);

    return true;
}

bool GUI::createWindow()
{
    Window root =
        RootWindow(display_, screen_);

    XSetWindowAttributes attributes{};

    attributes.background_pixel =
        BlackPixel(display_, screen_);

    attributes.event_mask =
        ExposureMask |
        KeyPressMask |
        ButtonPressMask |
        ButtonReleaseMask |
        PointerMotionMask |
        StructureNotifyMask |
        FocusChangeMask |
        PropertyChangeMask;

    window_ = XCreateWindow(
        display_,
        root,
        100,
        100,
        width_,
        height_,
        0,
        CopyFromParent,
        InputOutput,
        CopyFromParent,
        CWBackPixel | CWEventMask,
        &attributes
    );

    if (!window_)
    {
        std::fprintf(
            stderr,
            "terminally-hacked: unable to create X window\n"
        );

        return false;
    }

    XStoreName(
        display_,
        window_,
        "terminally-hacked"
    );

    wmDelete_ = XInternAtom(
        display_,
        "WM_DELETE_WINDOW",
        False
    );

    XSetWMProtocols(
        display_,
        window_,
        &wmDelete_,
        1
    );

    XMapWindow(display_, window_);
    XFlush(display_);

    return true;
}

void GUI::shutdown()
{
    renderer.reset();
    menu.reset();
    config.reset();

    if (display_)
    {
        XCloseDisplay(display_);
        display_ = nullptr;
    }
}

bool GUI::nextEvent(Event &result)
{
    result = Event{};

    if (!display_ || !XPending(display_))
        return false;

    XEvent event{};

    XNextEvent(
        display_,
        &event
    );

    handleEvent(
        event,
        result
    );

    return result.type != EventType::NoEvent;
}

void GUI::handleEvent(
    const XEvent &event,
    Event &result
)
{
    switch (event.type)
    {
    case Expose:
        redraw_ = true;
        break;

    case KeyPress:
        handleKey(
            event.xkey,
            result
        );
        break;

    case ButtonPress:
        handleButton(
            event.xbutton,
            result
        );
        break;

    case ButtonRelease:
        handleButtonRelease(
            event.xbutton,
            result
        );
        break;

    case MotionNotify:
        handleMotion(
            event.xmotion,
            result
        );
        break;

    case ConfigureNotify:
        handleConfigure(
            event.xconfigure,
            result
        );
        break;

    case ClientMessage:
        if (
            static_cast<Atom>(
                event.xclient.data.l[0]
            ) == wmDelete_
        )
        {
            quit_ = true;
            result.type = EventType::Quit;
        }

        break;

    case SelectionRequest:
        /*
         * Clipboard ownership is handled by
         * EventHandler, not GUI.
         */
        result.type = EventType::NoEvent;
        break;

    case SelectionNotify:
        /*
         * Terminal/EventHandler handles this.
         */
        result.type = EventType::NoEvent;
        break;

    default:
        break;
    }
}

void GUI::handleKey(
    const XKeyEvent &event,
    Event &result
)
{
    KeySym keysym =
        XLookupKeysym(
            const_cast<XKeyEvent *>(&event),
            0
        );

    bool ctrl =
        event.state & ControlMask;

    bool shift =
        event.state & ShiftMask;

    if (ctrl && shift && keysym == XK_T)
    {
        result.type = EventType::Key;
        result.newTab = true;
        return;
    }

    if (ctrl && shift && keysym == XK_W)
    {
        result.type = EventType::Key;
        result.closeTab = true;
        return;
    }

    if (ctrl && keysym == XK_Page_Down)
    {
        result.type = EventType::Key;
        result.nextTab = true;
        return;
    }

    if (ctrl && keysym == XK_Page_Up)
    {
        result.type = EventType::Key;
        result.previousTab = true;
        return;
    }

    if (ctrl && shift && keysym == XK_Q)
    {
        result.type = EventType::Quit;
        quit_ = true;
        return;
    }

    /*
     * Ctrl+Shift+C is intentionally sent as a Key event.
     *
     * Terminal handles copying through EventHandler.
     */
    result.type = EventType::Key;

    KeySym translated = 0;

    result.length =
        XLookupString(
            const_cast<XKeyEvent *>(&event),
            result.data,
            sizeof(result.data),
            &translated,
            nullptr
        );

    if (result.length == 0)
    {
        switch (keysym)
        {
        case XK_Return:
            result.data[0] = '\r';
            result.length = 1;
            break;

        case XK_BackSpace:
            result.data[0] = '\177';
            result.length = 1;
            break;

        case XK_Tab:
            result.data[0] = '\t';
            result.length = 1;
            break;

        case XK_Escape:
            result.data[0] = '\033';
            result.length = 1;
            break;

        case XK_Left:
            std::memcpy(
                result.data,
                "\033[D",
                3
            );
            result.length = 3;
            break;

        case XK_Right:
            std::memcpy(
                result.data,
                "\033[C",
                3
            );
            result.length = 3;
            break;

        case XK_Up:
            std::memcpy(
                result.data,
                "\033[A",
                3
            );
            result.length = 3;
            break;

        case XK_Down:
            std::memcpy(
                result.data,
                "\033[B",
                3
            );
            result.length = 3;
            break;

        default:
            result.type = EventType::NoEvent;
            break;
        }
    }
}

void GUI::handleButton(
    const XButtonEvent &event,
    Event &result
)
{
    constexpr int tabHeight = 30;
    constexpr int tabWidth = 140;

    if (event.button == Button3)
    {
        contextMenu_ = true;

        menuX_ = event.x;
        menuY_ = event.y;

        redraw_ = true;
        return;
    }

    if (contextMenu_)
    {
        constexpr int menuWidth = 120;
        constexpr int menuItemHeight = 24;

        if (
            event.x >= menuX_ &&
            event.x <= menuX_ + menuWidth
        )
        {
            int item =
                (event.y - menuY_) /
                menuItemHeight;

            /*
             * Context menu actions are processed
             * by Terminal/EventHandler.
             */
            (void)item;

            contextMenu_ = false;
            redraw_ = true;

            return;
        }

        contextMenu_ = false;
        redraw_ = true;

        return;
    }

    result.type = EventType::MousePress;

    result.button = event.button;
    result.x = event.x;
    result.y = event.y;

    /*
     * Tab selection remains GUI-level behavior.
     */
    if (
        event.button == Button1 &&
        event.y < tabHeight
    )
    {
        result.type = EventType::MousePress;

        result.tab =
            event.x / tabWidth;

        return;
    }
}

void GUI::handleButtonRelease(
    const XButtonEvent &event,
    Event &result
)
{
    result.type =
        EventType::MouseRelease;

    result.button =
        event.button;

    result.x =
        event.x;

    result.y =
        event.y;
}

void GUI::handleMotion(
    const XMotionEvent &event,
    Event &result
)
{
    result.type =
        EventType::MouseMotion;

    result.x =
        event.x;

    result.y =
        event.y;
}

void GUI::handleConfigure(
    const XConfigureEvent &event,
    Event &result
)
{
    width_ = event.width;
    height_ = event.height;

    updateGeometry();

    result.type =
        EventType::Resize;

    result.columns = columns_;
    result.rows = rows_;

    redraw_ = true;
}

void GUI::updateGeometry()
{
    columns_ =
        width_ / cellWidth_;

    rows_ =
        (height_ - 30) / cellHeight_;

    if (columns_ < 1)
        columns_ = 1;

    if (rows_ < 1)
        rows_ = 1;
}

void GUI::draw(
    const std::vector<std::unique_ptr<Tab>> &tabs,
    size_t activeTab
)
{
    if (!renderer || !redraw_)
        return;

    redraw_ = false;

    renderer->fill(
        config->background(),
        0,
        0,
        width_,
        height_
    );

    drawTabs(
        tabs,
        activeTab
    );

    if (
        !tabs.empty() &&
        activeTab < tabs.size()
    )
    {
        drawTerminal(
            *tabs[activeTab]
        );
    }

    if (contextMenu_)
        drawContextMenu();

    XFlush(display_);
}

void GUI::drawTabs(
    const std::vector<std::unique_ptr<Tab>> &tabs,
    size_t activeTab
)
{
    constexpr int tabHeight = 30;
    constexpr int tabWidth = 140;

    renderer->fill(
        config->tabInactive(),
        0,
        0,
        width_,
        tabHeight
    );

    for (size_t i = 0; i < tabs.size(); ++i)
    {
        unsigned long color =
            i == activeTab
                ? config->tabActive()
                : config->tabInactive();

        int x =
            static_cast<int>(
                i * tabWidth
            );

        renderer->fill(
            color,
            x,
            0,
            tabWidth - 1,
            tabHeight - 1
        );

        renderer->text(
            tabs[i]->title(),
            x + 10,
            20
        );
    }
}

void GUI::drawContextMenu()
{
    constexpr int menuWidth = 120;
    constexpr int menuItemHeight = 24;

    renderer->fill(
        config->tabInactive(),
        menuX_,
        menuY_,
        menuWidth,
        menuItemHeight * 3
    );

    renderer->text(
        "Copy",
        menuX_ + 10,
        menuY_ + 17
    );

    renderer->text(
        "Paste",
        menuX_ + 10,
        menuY_ + 41
    );

    renderer->text(
        "Select All",
        menuX_ + 10,
        menuY_ + 65
    );
}

void GUI::requestRedraw()
{
    redraw_ = true;
}

void GUI::drawTerminal(
    const Tab &tab
)
{
    constexpr int tabHeight = 30;

    const auto &screen =
        tab.screen();

    int baseline =
        renderer->font()->ascent;

    for (size_t y = 0; y < screen.size(); ++y)
    {
        renderer->text(
            screen[y],
            2,
            tabHeight +
                static_cast<int>(y) *
                    cellHeight_ +
                baseline
        );
    }

    renderer->fill(
        config->foreground(),
        tab.cursorX() * cellWidth_,
        tabHeight +
            tab.cursorY() * cellHeight_,
        2,
        cellHeight_
    );
}

bool GUI::shouldQuit() const
{
    return quit_;
}

Display *GUI::display() const
{
    return display_;
}

Window GUI::window() const
{
    return window_;
}

int GUI::width() const
{
    return width_;
}

int GUI::height() const
{
    return height_;
}

int GUI::columns() const
{
    return columns_;
}

int GUI::rows() const
{
    return rows_;
}

int GUI::cellWidth() const
{
    return cellWidth_;
}

int GUI::cellHeight() const
{
    return cellHeight_;
}