#include "Terminal.hpp"

#include "GUI.hpp"
#include "Tab.hpp"
#include "EventHandler.hpp"

#include <X11/Xlib.h>
#include <X11/keysym.h>

#include <cstdio>
#include <cstddef>
#include <string>

Terminal::Terminal()
{
}

Terminal::~Terminal()
{
    tabs.clear();

    eventHandler.reset();
    gui.reset();
}

bool Terminal::initialize()
{
    gui = std::make_unique<GUI>();

    if (!gui->initialize())
    {
        std::fprintf(
            stderr,
            "terminally-hacked: GUI initialization failed\n"
        );

        return false;
    }

    eventHandler =
        std::make_unique<EventHandler>();

    eventHandler->initialize(
        gui->display(),
        gui->window()
    );

    createTab();

    if (tabs.empty())
        return false;

    running = true;

    return true;
}

void Terminal::run()
{
    while (
        running &&
        !gui->shouldQuit()
    )
    {
        processEvents();
        processPTY();

        gui->draw(
            tabs,
            activeTab
        );
    }
}

void Terminal::processEvents()
{
    GUI::Event event;

    while (gui->nextEvent(event))
    {
        switch (event.type)
        {
        case GUI::EventType::NoEvent:
            break;

        case GUI::EventType::Quit:
            running = false;
            break;

        case GUI::EventType::Key:
        {
            if (tabs.empty())
                break;

            if (event.newTab)
            {
                createTab();
                break;
            }

            if (event.closeTab)
            {
                closeTab();
                break;
            }

            if (event.nextTab)
            {
                nextTab();
                break;
            }

            if (event.previousTab)
            {
                previousTab();
                break;
            }

            tabs[activeTab]->write(
                event.data,
                event.length
            );

            break;
        }

        case GUI::EventType::MousePress:
        {
            if (tabs.empty())
                break;

            /*
             * Tab click.
             */
            if (
                event.tab >= 0 &&
                event.y < 30 &&
                event.tab <
                    static_cast<int>(
                        tabs.size()
                    )
            )
            {
                activeTab =
                    static_cast<size_t>(
                        event.tab
                    );

                gui->requestRedraw();

                break;
            }

            /*
             * Middle mouse button = paste.
             */
            if (event.button == Button2)
            {
                eventHandler->requestPaste(
                    gui->display(),
                    gui->window()
                );

                gui->requestRedraw();

                break;
            }

            /*
             * Left mouse button = selection.
             */
            eventHandler->handleMousePress(
                event.button,
                event.x,
                event.y,
                *tabs[activeTab],
                gui->cellWidth(),
                gui->cellHeight(),
                30,
                gui->columns(),
                gui->rows()
            );

            gui->requestRedraw();

            break;
        }

        case GUI::EventType::MouseRelease:
        {
            eventHandler->handleMouseRelease(
                event.button
            );

            /*
             * When left-button selection ends,
             * make the selected text available through
             * PRIMARY and CLIPBOARD.
             */
            if (
                event.button == Button1 &&
                !tabs.empty() &&
                eventHandler->hasSelection()
            )
            {
                eventHandler->copySelection(
                    gui->display(),
                    gui->window(),
                    *tabs[activeTab]
                );
            }

            gui->requestRedraw();

            break;
        }

        case GUI::EventType::MouseMotion:
        {
            if (tabs.empty())
                break;

            eventHandler->handleMouseMotion(
                event.x,
                event.y,
                gui->cellWidth(),
                gui->cellHeight(),
                30,
                gui->columns(),
                gui->rows()
            );

            gui->requestRedraw();

            break;
        }

        case GUI::EventType::Resize:
        {
            for (auto &tab : tabs)
            {
                tab->resize(
                    event.columns,
                    event.rows
                );
            }

            break;
        }

        case GUI::EventType::Paste:
        {
            /*
             * Paste events are handled through X11
             * SelectionNotify below.
             */
            break;
        }
        }
    }

    /*
     * Handle X11 clipboard events.
     *
     * GUI::nextEvent() handles the normal terminal
     * events, while SelectionRequest and SelectionNotify
     * are handled here.
     */
    while (XPending(gui->display()))
    {
        XEvent xevent{};

        XNextEvent(
            gui->display(),
            &xevent
        );

        if (xevent.type == SelectionRequest)
        {
            eventHandler->handleSelectionRequest(
                gui->display(),
                gui->window(),
                xevent.xselectionrequest
            );
        }
        else if (xevent.type == SelectionNotify)
        {
            std::string pasteText;

            if (
                eventHandler->handleSelectionNotify(
                    gui->display(),
                    xevent.xselection,
                    pasteText
                )
            )
            {
                if (
                    !tabs.empty() &&
                    !pasteText.empty()
                )
                {
                    tabs[activeTab]->write(
                        pasteText.data(),
                        static_cast<int>(
                            pasteText.size()
                        )
                    );

                    gui->requestRedraw();
                }
            }
        }
        else
        {
            /*
             * This wasn't a clipboard event.
             * Put it back so the normal GUI event
             * processing can handle it.
             */
            XPutBackEvent(
                gui->display(),
                &xevent
            );

            break;
        }
    }
}

void Terminal::processPTY()
{
    for (auto &tab : tabs)
    {
        int beforeX =
            tab->cursorX();

        int beforeY =
            tab->cursorY();

        tab->read();

        if (
            tab->cursorX() != beforeX ||
            tab->cursorY() != beforeY
        )
        {
            gui->requestRedraw();
        }
    }
}

void Terminal::createTab()
{
    auto tab =
        std::make_unique<Tab>();

    if (
        !tab->start(
            gui->columns(),
            gui->rows()
        )
    )
    {
        std::fprintf(
            stderr,
            "terminally-hacked: unable to start shell\n"
        );

        return;
    }

    tabs.push_back(
        std::move(tab)
    );

    activeTab =
        tabs.size() - 1;
}

void Terminal::closeTab()
{
    if (tabs.empty())
        return;

    tabs.erase(
        tabs.begin() + activeTab
    );

    if (tabs.empty())
    {
        running = false;
        return;
    }

    if (
        activeTab >= tabs.size()
    )
    {
        activeTab =
            tabs.size() - 1;
    }
}

void Terminal::nextTab()
{
    if (tabs.empty())
        return;

    activeTab =
        (activeTab + 1) %
        tabs.size();
}

void Terminal::previousTab()
{
    if (tabs.empty())
        return;

    if (activeTab == 0)
    {
        activeTab =
            tabs.size() - 1;
    }
    else
    {
        --activeTab;
    }
}