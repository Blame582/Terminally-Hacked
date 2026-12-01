#include "Config.hpp"

Config::Config()
    : fontName("Noto Sans Mono"),
      size(14),
      bg(0x101010),
      fg(0xd0d0d0),
      active(0x303030),
      inactive(0x202020)
{
}


const std::string &Config::font() const{
    return fontName;
}


int Config::fontSize() const{
    return size;
}


unsigned long Config::background() const{
    return bg;
}


unsigned long Config::foreground() const{
    return fg;
}


unsigned long Config::tabActive() const{
    return active;
}


unsigned long Config::tabInactive() const{
    return inactive;
}
