#pragma once
#include <ncurses.h>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>

// Bracketed paste uses distinct terminal sequences, not editing shortcuts.
constexpr int PASTE_BEGIN = KEY_MAX + 1;

inline bool enable_terminal_paste() {
    if (define_key("\033[200~", PASTE_BEGIN) == ERR) return false;
    std::fputs("\033[?2004h", stdout);
    std::fflush(stdout);
    return true;
}

inline void disable_terminal_paste() {
    std::fputs("\033[?2004l", stdout);
    std::fflush(stdout);
}

// Treat all bytes inside the brackets as data, even escape sequences.
// Never expose a partially received or oversized transaction to the editor.
inline std::optional<std::string> read_terminal_paste() {
    constexpr std::string_view end = "\033[201~";
    constexpr std::size_t limit = 16 * 1024 * 1024;
    keypad(stdscr, FALSE);
    // raw() does not disable ncurses' CR-to-LF input translation.
    // Preserve CRLF and lone CR bytes until Buffer::insert_text handles them.
    nonl();
    wtimeout(stdscr, 2000);
    std::string text;
    std::size_t matched = 0;
    bool overflow = false;
    bool complete = false;
    const auto append = [&](char byte) {
        if (text.size() < limit) text += byte;
        else overflow = true;
    };
    for (;;) {
        const int ch = getch();
        if (ch == KEY_RESIZE) continue;
        if (ch == ERR) { flushinp(); break; }
        if (ch < 0 || ch > 255) continue;
        const char byte = static_cast<char>(ch);
        if (byte == end[matched]) {
            if (++matched == end.size()) { complete = true; break; }
        } else {
            for (std::size_t i = 0; i < matched; ++i) append(end[i]);
            matched = 0;
            if (byte == end[0]) matched = 1;
            else append(byte);
        }
    }
    wtimeout(stdscr, -1);
    nl(); // Restore the application's normal Enter-key translation.
    keypad(stdscr, TRUE);
    if (!complete || overflow) return std::nullopt;
    return text;
}
