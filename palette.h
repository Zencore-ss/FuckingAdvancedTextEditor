#pragma once
#include <ncurses.h>
#include <string>

enum {
    NAVI_BASE = 16, NAVI_TEXT, NAVI_LAVENDER, NAVI_BLUE, NAVI_TEAL,
    NAVI_GREEN, NAVI_YELLOW, NAVI_PEACH, NAVI_RED, NAVI_MAUVE,
    NAVI_PINK, NAVI_SUBTEXT, NAVI_SURFACE, NAVI_OVERLAY, NAVI_MANTLE,
};

void palette_init();
int  color_from_name(const std::string& name, bool& bright);
int  get_pair(int fg, int bg);
