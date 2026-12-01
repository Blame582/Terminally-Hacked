#include "Renderer.hpp"

#include <fontconfig/fontconfig.h>


Renderer::Renderer(
    Display *display_,
    int screen_,
    Window window_,
    const std::string &fontName_,
    int fontSize_
)
    : display(display_),
      screen(screen_),
      window(window_),
      fontName(fontName_),
      fontSize(fontSize_)
{
}


Renderer::~Renderer()
{
    if (xftFont)
        XftFontClose(
            display,
            xftFont
        );

    if (draw)
        XftDrawDestroy(draw);

    if (foregroundColor.pixel)
        XftColorFree(
            display,
            visual,
            colormap,
            &foregroundColor
        );
}


bool Renderer::initialize()
{
    visual =
        DefaultVisual(
            display,
            screen
        );

    colormap =
        DefaultColormap(
            display,
            screen
        );


    draw =
        XftDrawCreate(
            display,
            window,
            visual,
            colormap
        );

    if (!draw)
        return false;


    std::string fontSpec =
        fontName +
        "-" +
        std::to_string(fontSize);


    xftFont =
        XftFontOpenName(
            display,
            screen,
            fontSpec.c_str()
        );


    if (!xftFont)
        return false;


    XRenderColor color{};

    color.red = 0xd0d0;
    color.green = 0xd0d0;
    color.blue = 0xd0d0;
    color.alpha = 0xffff;


    if (
        !XftColorAllocValue(
            display,
            visual,
            colormap,
            &color,
            &foregroundColor
        )
    )
        return false;


    return true;
}


void Renderer::clear()
{
    XClearWindow(
        display,
        window
    );
}


void Renderer::fill(
    unsigned long color,
    int x,
    int y,
    unsigned int width_,
    unsigned int height_
)
{
    GC gc =
        XCreateGC(
            display,
            window,
            0,
            nullptr
        );

    XSetForeground(
        display,
        gc,
        color
    );

    XFillRectangle(
        display,
        window,
        gc,
        x,
        y,
        width_,
        height_
    );

    XFreeGC(
        display,
        gc
    );
}


void Renderer::text(
    const std::string &text_,
    int x,
    int y
)
{
    text(
        text_.c_str(),
        text_.size(),
        x,
        y
    );
}


void Renderer::text(
    const char *text_,
    int length,
    int x,
    int y
)
{
    if (!draw || !xftFont)
        return;

    XftDrawStringUtf8(
        draw,
        &foregroundColor,
        xftFont,
        x,
        y,
        reinterpret_cast<
            const FcChar8 *
        >(text_),
        length
    );
}


void Renderer::line(
    unsigned long color,
    int x1,
    int y1,
    int x2,
    int y2
)
{
    GC gc =
        XCreateGC(
            display,
            window,
            0,
            nullptr
        );

    XSetForeground(
        display,
        gc,
        color
    );

    XDrawLine(
        display,
        window,
        gc,
        x1,
        y1,
        x2,
        y2
    );

    XFreeGC(
        display,
        gc
    );
}


int Renderer::fontWidth() const{
    if (!xftFont)
        return 0;
        
    XGlyphInfo extents{};
    XftTextExtentsUtf8(
        display,
        xftFont,
        reinterpret_cast<const FcChar8 *>("M"),
        1,
        &extents
    );

    return extents.xOff;
}


int Renderer::fontHeight() const
{
    if (!xftFont)
        return 0;

    return
        xftFont->ascent +
        xftFont->descent;
}


XftFont *Renderer::font() const
{
    return xftFont;
}


XftColor &Renderer::foreground()
{
    return foregroundColor;
}
