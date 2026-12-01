#include "PTY.hpp"

#include <pty.h>
#include <utmp.h>

#include <unistd.h>
#include <signal.h>
#include <sys/ioctl.h>

#include <cstdlib>
#include <cstring>


PTY::PTY()
    : masterFd_(-1),
      childPid_(-1)
{
}


PTY::~PTY()
{
    stop();
}


bool PTY::start(
    int columns,
    int rows
)
{
    struct winsize size{};

    size.ws_col =
        static_cast<unsigned short>(columns);

    size.ws_row =
        static_cast<unsigned short>(rows);

    size.ws_xpixel = 0;
    size.ws_ypixel = 0;


    const char *shell =
        std::getenv("SHELL");


    if (!shell || !*shell)
        shell = "/bin/bash";


    childPid_ =
        forkpty(
            &masterFd_,
            nullptr,
            nullptr,
            &size
        );


    if (childPid_ < 0)
    {
        masterFd_ = -1;
        childPid_ = -1;

        return false;
    }


    /*
     * Child process.
     *
     * forkpty() has already made the
     * slave PTY our controlling terminal.
     */

    if (childPid_ == 0)
    {
        setenv(
            "TERM",
            "xterm-256color",
            1
        );


        execl(
            shell,
            shell,
            "-i",
            nullptr
        );


        _exit(127);
    }


    /*
     * Parent process.
     */

    return true;
}


void PTY::stop()
{
    if (childPid_ > 0)
    {
        kill(
            childPid_,
            SIGHUP
        );

        childPid_ = -1;
    }


    if (masterFd_ >= 0)
    {
        close(masterFd_);

        masterFd_ = -1;
    }
}


bool PTY::write(
    const char *data,
    int length
)
{
    if (masterFd_ < 0)
        return false;


    int result =
        ::write(
            masterFd_,
            data,
            static_cast<size_t>(length)
        );


    return result == length;
}


int PTY::read(
    char *buffer,
    int size
)
{
    if (masterFd_ < 0)
        return -1;


    return ::read(
        masterFd_,
        buffer,
        static_cast<size_t>(size)
    );
}


bool PTY::running() const
{
    return
        masterFd_ >= 0 &&
        childPid_ > 0;
}


int PTY::fd() const
{
    return masterFd_;
}
