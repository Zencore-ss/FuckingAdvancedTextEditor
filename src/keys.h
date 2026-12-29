#pragma once
#include <ncurses.h>

// Private key codes outside the normal ncurses/terminfo key range.
constexpr int FATE_CTRL_HOME = 0x1000;
constexpr int FATE_CTRL_END = 0x1001;
constexpr int FATE_MARK = 0x1002;
constexpr int FATE_COPY = 0x1003;
constexpr int FATE_DELETE_REGION = 0x1004;
constexpr int FATE_INDENT = 0x1005;
constexpr int FATE_UNINDENT = 0x1006;

inline void register_editing_keys() {
    define_key("\033[1;5H", FATE_CTRL_HOME);
    define_key("\033[1;5F", FATE_CTRL_END);
    define_key("\033[7;5~", FATE_CTRL_HOME);
    define_key("\033[8;5~", FATE_CTRL_END);
    define_key("\033[1;5~", FATE_CTRL_HOME);
    define_key("\033[4;5~", FATE_CTRL_END);
    define_key("\033a", FATE_MARK);
    define_key("\0336", FATE_COPY);
    define_key("\033[3;3~", FATE_DELETE_REGION);
    define_key("\033\033[3~", FATE_DELETE_REGION);
    define_key("\033i", FATE_INDENT);
    define_key("\033u", FATE_UNINDENT);
}
