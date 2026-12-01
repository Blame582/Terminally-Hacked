#ifndef EVENT_HANDLER_HPP
#define EVENT_HANDLER_HPP

#include <X11/Xlib.h>

#include <cstddef>
#include <string>

class Tab;

class EventHandler
{
public:
    EventHandler();
    ~EventHandler();

    void initialize(
        Display *display,
        Window window
    );

    void handleMousePress(
        unsigned int button,
        int x,
        int y,
        Tab &tab,
        int cellWidth,
        int cellHeight,
        int tabHeight,
        int columns,
        int rows
    );

    void handleMouseRelease(
        unsigned int button
    );

    void handleMouseMotion(
        int x,
        int y,
        int cellWidth,
        int cellHeight,
        int tabHeight,
        int columns,
        int rows
    );

    bool hasSelection() const;
    bool selecting() const;

    void clearSelection();

    void selectAll(
        const Tab &tab
    );

    std::string getSelectionText(
        const Tab &tab
    ) const;

    bool copySelection(
        Display *display,
        Window window,
        const Tab &tab
    );

    bool requestPaste(
        Display *display,
        Window window
    );

    bool handleSelectionRequest(
        Display *display,
        Window window,
        const XSelectionRequestEvent &event
    );

    bool handleSelectionNotify(
        Display *display,
        const XSelectionEvent &event,
        std::string &pasteText
    );

    int selectionStartX() const;
    int selectionStartY() const;
    int selectionEndX() const;
    int selectionEndY() const;

private:
    bool selecting_ = false;
    bool hasSelection_ = false;

    int selectionStartX_ = 0;
    int selectionStartY_ = 0;

    int selectionEndX_ = 0;
    int selectionEndY_ = 0;

    Display *display_ = nullptr;
    Window window_ = 0;

    Atom clipboard_ = 0;
    Atom primary_ = 0;
    Atom utf8String_ = 0;
    Atom targets_ = 0;
    Atom clipboardProperty_ = 0;

    std::string selectionText_;
    std::string pasteText_;
};

#endif