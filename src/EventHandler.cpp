#include "EventHandler.hpp"
#include "Tab.hpp"

#include <X11/Xatom.h>
#include <X11/keysym.h>

#include <algorithm>
#include <cstddef>
#include <cstring>

EventHandler::EventHandler()
{
}

EventHandler::~EventHandler()
{
}

void EventHandler::initialize(
    Display *display,
    Window window
)
{
    display_ = display;
    window_ = window;

    clipboard_ = XInternAtom(
        display_,
        "CLIPBOARD",
        False
    );

    primary_ = XA_PRIMARY;

    utf8String_ = XInternAtom(
        display_,
        "UTF8_STRING",
        False
    );

    targets_ = XInternAtom(
        display_,
        "TARGETS",
        False
    );

    clipboardProperty_ = XInternAtom(
        display_,
        "TERMINALLY_HACKED_CLIPBOARD",
        False
    );
}

void EventHandler::handleMousePress(
    unsigned int button,
    int x,
    int y,
    Tab &tab,
    int cellWidth,
    int cellHeight,
    int tabHeight,
    int columns,
    int rows
)
{
    /*
     * Middle mouse button:
     * paste the X11 CLIPBOARD.
     */
    if (button == Button2)
    {
        return;
    }

    /*
     * Left mouse button:
     * begin text selection.
     */
    if (button != Button1)
        return;

    if (y < tabHeight)
        return;

    if (cellWidth <= 0 || cellHeight <= 0)
        return;

    int sx = x / cellWidth;
    int sy = (y - tabHeight) / cellHeight;

    if (sx < 0)
        sx = 0;

    if (sy < 0)
        sy = 0;

    if (columns > 0 && sx >= columns)
        sx = columns - 1;

    if (rows > 0 && sy >= rows)
        sy = rows - 1;

    selectionStartX_ = sx;
    selectionStartY_ = sy;

    selectionEndX_ = sx;
    selectionEndY_ = sy;

    selecting_ = true;
    hasSelection_ = true;

    (void)tab;
}

void EventHandler::handleMouseRelease(
    unsigned int button
)
{
    if (button != Button1)
        return;

    selecting_ = false;
}

void EventHandler::handleMouseMotion(
    int x,
    int y,
    int cellWidth,
    int cellHeight,
    int tabHeight,
    int columns,
    int rows
)
{
    if (!selecting_)
        return;

    if (cellWidth <= 0 || cellHeight <= 0)
        return;

    int ex = x / cellWidth;
    int ey = (y - tabHeight) / cellHeight;

    if (ex < 0)
        ex = 0;

    if (ey < 0)
        ey = 0;

    if (columns > 0 && ex >= columns)
        ex = columns - 1;

    if (rows > 0 && ey >= rows)
        ey = rows - 1;

    selectionEndX_ = ex;
    selectionEndY_ = ey;
}

bool EventHandler::copySelection(
    Display *display,
    Window window,
    const Tab &tab
)
{
    if (!display || !window)
        return false;

    if (!hasSelection_)
        return false;

    selectionText_ = getSelectionText(tab);

    if (selectionText_.empty())
        return false;

    clipboard_ = XInternAtom(
        display,
        "CLIPBOARD",
        False
    );

    primary_ = XA_PRIMARY;

    utf8String_ = XInternAtom(
        display,
        "UTF8_STRING",
        False
    );

    targets_ = XInternAtom(
        display,
        "TARGETS",
        False
    );

    clipboardProperty_ = XInternAtom(
        display,
        "TERMINALLY_HACKED_CLIPBOARD",
        False
    );

    XSetSelectionOwner(
        display,
        primary_,
        window,
        CurrentTime
    );

    XSetSelectionOwner(
        display,
        clipboard_,
        window,
        CurrentTime
    );

    XFlush(display);

    return true;
}

bool EventHandler::requestPaste(
    Display *display,
    Window window
)
{
    if (!display || !window)
        return false;

    clipboard_ = XInternAtom(
        display,
        "CLIPBOARD",
        False
    );

    utf8String_ = XInternAtom(
        display,
        "UTF8_STRING",
        False
    );

    clipboardProperty_ = XInternAtom(
        display,
        "TERMINALLY_HACKED_CLIPBOARD",
        False
    );

    XConvertSelection(
        display,
        clipboard_,
        utf8String_,
        clipboardProperty_,
        window,
        CurrentTime
    );

    XFlush(display);

    return true;
}

bool EventHandler::handleSelectionRequest(
    Display *display,
    Window window,
    const XSelectionRequestEvent &event
)
{
    if (!display || !window)
        return false;

    XEvent response{};

    response.xselection.type = SelectionNotify;
    response.xselection.display = display;
    response.xselection.requestor = event.requestor;
    response.xselection.selection = event.selection;
    response.xselection.target = event.target;
    response.xselection.time = event.time;
    response.xselection.property = None;

    /*
     * If the requestor supplied None as the property,
     * use the target atom as the property.
     */
    Atom property = event.property;

    if (property == None)
        property = event.target;

    if (event.target == targets_)
    {
        Atom supportedTargets[] =
        {
            utf8String_,
            XA_STRING,
            targets_
        };

        XChangeProperty(
            display,
            event.requestor,
            property,
            XA_ATOM,
            32,
            PropModeReplace,
            reinterpret_cast<unsigned char *>(
                supportedTargets
            ),
            3
        );

        response.xselection.property = property;
    }
    else if (
        event.target == utf8String_ ||
        event.target == XA_STRING
    )
    {
        Atom type =
            event.target == utf8String_
                ? utf8String_
                : XA_STRING;

        XChangeProperty(
            display,
            event.requestor,
            property,
            type,
            8,
            PropModeReplace,
            reinterpret_cast<const unsigned char *>(
                selectionText_.data()
            ),
            static_cast<int>(
                selectionText_.size()
            )
        );

        response.xselection.property = property;
    }

    XSendEvent(
        display,
        event.requestor,
        False,
        0,
        &response
    );

    XFlush(display);

    return true;
}

bool EventHandler::handleSelectionNotify(
    Display *display,
    const XSelectionEvent &event,
    std::string &pasteText
)
{
    if (!display)
        return false;

    if (event.selection != clipboard_)
        return false;

    if (event.property == None)
        return false;

    Atom actualType = None;
    int actualFormat = 0;
    unsigned long itemCount = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = nullptr;

    int status = XGetWindowProperty(
        display,
        event.requestor,
        event.property,
        0,
        1024 * 1024,
        True,
        AnyPropertyType,
        &actualType,
        &actualFormat,
        &itemCount,
        &bytesAfter,
        &data
    );

    if (status != Success)
        return false;

    if (!data)
        return false;

    if (actualFormat == 8)
    {
        pasteText.assign(
            reinterpret_cast<char *>(data),
            itemCount
        );
    }

    XFree(data);

    return !pasteText.empty();
}

std::string EventHandler::getSelectionText(
    const Tab &tab
) const
{
    const auto &screen = tab.screen();

    if (screen.empty())
        return {};

    int sx = selectionStartX_;
    int sy = selectionStartY_;
    int ex = selectionEndX_;
    int ey = selectionEndY_;

    /*
     * Normalize selection so start is before end.
     */
    if (
        sy > ey ||
        (sy == ey && sx > ex)
    )
    {
        std::swap(sx, ex);
        std::swap(sy, ey);
    }

    std::string result;

    for (int y = sy; y <= ey; ++y)
    {
        if (
            y < 0 ||
            y >= static_cast<int>(screen.size())
        )
        {
            continue;
        }

        const std::string &line = screen[y];

        int start = 0;
        int end = static_cast<int>(line.size());

        if (y == sy)
            start = sx;

        if (y == ey)
            end = ex + 1;

        if (start < 0)
            start = 0;

        if (end < start)
            end = start;

        if (start > static_cast<int>(line.size()))
            start = static_cast<int>(line.size());

        if (end > static_cast<int>(line.size()))
            end = static_cast<int>(line.size());

        if (end > start)
        {
            result.append(
                line,
                static_cast<std::size_t>(start),
                static_cast<std::size_t>(end - start)
            );
        }

        if (y != ey)
            result.push_back('\n');
    }

    return result;
}

void EventHandler::selectAll(
    const Tab &tab
)
{
    const auto &screen = tab.screen();

    if (screen.empty())
        return;

    selectionStartX_ = 0;
    selectionStartY_ = 0;

    selectionEndY_ =
        static_cast<int>(screen.size()) - 1;

    selectionEndX_ =
        static_cast<int>(
            screen.back().size()
        ) - 1;

    if (selectionEndX_ < 0)
        selectionEndX_ = 0;

    hasSelection_ = true;
    selecting_ = false;
}

bool EventHandler::selecting() const
{
    return selecting_;
}

bool EventHandler::hasSelection() const
{
    return hasSelection_;
}

int EventHandler::selectionStartX() const
{
    return selectionStartX_;
}

int EventHandler::selectionStartY() const
{
    return selectionStartY_;
}

int EventHandler::selectionEndX() const
{
    return selectionEndX_;
}

int EventHandler::selectionEndY() const
{
    return selectionEndY_;
}

void EventHandler::clearSelection()
{
    selecting_ = false;
    hasSelection_ = false;
    selectionText_.clear();
    pasteText_.clear();
}