AUTOMAKE_OPTIONS = subdir-objects

bin_PROGRAMS = terminally-hacked

terminally_hacked_SOURCES = \
    src/main.cpp \
    src/Terminal.cpp \
    src/Terminal.hpp \
    src/GUI.cpp \
    src/GUI.hpp \
    src/EventHandler.cpp \
    src/EventHandler.hpp \
    src/PTY.cpp \
    src/PTY.hpp \
    src/Renderer.cpp \
    src/Renderer.hpp \
    src/Config.cpp \
    src/Config.hpp \
    src/Menu.cpp \
    src/Menu.hpp \
    src/Tab.cpp \
    src/Tab.hpp

terminally_hacked_CXXFLAGS = \
    $(X11_CFLAGS) \
    $(FREETYPE_CFLAGS) \
    -std=c++17

terminally_hacked_LDADD = \
    $(X11_LIBS) \
    -lXft \
    $(FREETYPE_LIBS) \
    -lutil