#ifndef TERMINAL_HPP
#define TERMINAL_HPP

#include <memory>
#include <vector>

class GUI;
class Tab;
class EventHandler;

class Terminal
{
public:
    Terminal();
    ~Terminal();

    bool initialize();
    void run();

private:
    void processEvents();
    void processPTY();

    void createTab();
    void closeTab();
    void nextTab();
    void previousTab();

    std::unique_ptr<GUI> gui;
    std::unique_ptr<EventHandler> eventHandler;

    std::vector<std::unique_ptr<Tab>> tabs;

    size_t activeTab = 0;

    bool running = false;
};

#endif