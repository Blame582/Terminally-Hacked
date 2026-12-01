#include "Terminal.hpp"

int main()
{
    Terminal terminal;

    if (!terminal.initialize())
        return 1;

    terminal.run();

    return 0;
}
