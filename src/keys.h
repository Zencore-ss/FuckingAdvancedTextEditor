#pragma once
#include <ncurses.h>

// Private key codes outside the normal ncurses/terminfo key range.
constexpr int FATE_CTRL_HOME = 0x1000;
constexpr int FATE_CTRL_END = 0x1001;

inline void register_editing_keys() {
    define_key("\033[1;5H", FATE_CTRL_HOME);
    define_key("\033[1;5F", FATE_CTRL_END);
    define_key("\033[7;5~", FATE_CTRL_HOME);
    define_key("\033[8;5~", FATE_CTRL_END);
    define_key("\033[1;5~", FATE_CTRL_HOME);
    define_key("\033[4;5~", FATE_CTRL_END);
}
