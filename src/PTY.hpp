#ifndef PTY_HPP
#define PTY_HPP


class PTY
{
public:
    PTY();
    ~PTY();

    bool start(
        int columns,
        int rows
    );

    void stop();

    bool write(
        const char *data,
        int length
    );

    int read(
        char *buffer,
        int size
    );

    bool running() const;

    int fd() const;

private:
    int masterFd_;
    int childPid_;
};

#endif
