#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>

class Config
{
public:
    Config();

    const std::string &font() const;

    int fontSize() const;

    unsigned long background() const;
    unsigned long foreground() const;

    unsigned long tabActive() const;
    unsigned long tabInactive() const;

private:
    std::string fontName;

    int size;

    unsigned long bg;
    unsigned long fg;

    unsigned long active;
    unsigned long inactive;
};

#endif
