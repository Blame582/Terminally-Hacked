AC_INIT([terminally-hacked], [0.1.0])

AM_INIT_AUTOMAKE([foreign subdir-objects])

AC_PROG_CXX
AC_PROG_CC

PKG_PROG_PKG_CONFIG

PKG_CHECK_MODULES([X11], [x11])

PKG_CHECK_MODULES([FREETYPE], [freetype2])

AC_CHECK_LIB(
    [util],
    [forkpty],
    [],
    [AC_MSG_ERROR([libutil with forkpty is required])]
)

AC_CONFIG_HEADERS([config.h])

AC_CONFIG_FILES([
    Makefile
])

AC_OUTPUT