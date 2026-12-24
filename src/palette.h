#pragma once
#include <ncurses.h>
#include <string>

enum {
    FATE_BASE = 16, FATE_TEXT, FATE_LAVENDER, FATE_BLUE, FATE_TEAL,
    FATE_GREEN, FATE_YELLOW, FATE_PEACH, FATE_RED, FATE_MAUVE,
    FATE_PINK, FATE_SUBTEXT, FATE_SURFACE, FATE_OVERLAY, FATE_MANTLE,
};

void palette_init();
int  color_from_name(const std::string& name, bool& bright);
int  get_pair(int fg, int bg);
