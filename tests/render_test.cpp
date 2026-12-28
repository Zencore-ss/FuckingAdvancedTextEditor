#include "palette.h"
#include "render.h"
#include "paste.h"
#include "keys.h"
#include "pages.h"

#include <cstdio>
#include <clocale>
#include <cstdlib>
#include <iostream>
#include <string>
#include <unistd.h>

static std::string row_text(int row) {
    std::string text;
    for (int x = 0; x < COLS; ++x)
        text += static_cast<char>(mvinch(row, x) & A_CHARTEXT);
    return text;
}

static bool test_footer() {
    Buffer buf;
    const Config cfg;
    for (int width : {32, 40, 71, 76, 80, 100}) {
        if (resizeterm(24, width) == ERR) return false;
        for (auto mode : {MODE_INSERT, MODE_NORMAL}) {
            render_draw(buf, cfg, nullptr, mode, "", "");
            const auto footer = row_text(LINES - 1);
            if (footer.find("^G Help") == std::string::npos ||
                footer.find("Alt+C Config") == std::string::npos) return false;
            const bool tools_visible = footer.find("Alt+T Tools") != std::string::npos;
            if (tools_visible != (width >= 71)) return false;
            if (mode == MODE_NORMAL) {
                if (footer.find("i Insert") == std::string::npos ||
                    footer.find("^K") != std::string::npos ||
                    footer.find("Esc Normal") != std::string::npos) return false;
            } else if (footer.find("Esc Normal") == std::string::npos) return false;
            const bool final_shortcut = footer.find(mode == MODE_INSERT ? "^U Paste" : "u Undo")
                                        != std::string::npos;
            if (final_shortcut != (width >= 100)) return false;
            if (mode == MODE_INSERT &&
                (footer.find("^K Cut") != std::string::npos) != final_shortcut) return false;
            const int pair = PAIR_NUMBER(mvinch(LINES - 3, 2));
            short fg = 0, bg = 0;
            if (pair_content(pair, &fg, &bg) == ERR) return false;
            if (can_change_color() && COLORS > FATE_SURFACE) {
                if (fg != FATE_TEXT || bg != FATE_SURFACE) return false;
            } else if (fg != COLOR_WHITE || bg != COLOR_BLACK) return false;
        }
    }
    return true;
}

static bool test_soft_wrap() {
    Config cfg;
    cfg.soft_wrap = true;
    cfg.tab_width = 4;
    Buffer buf;
    buf.lines = {"1234567890abcdefghijkl", "next", "", "a\tb", "last"};
    const auto original = buf.lines;
    // Six columns of gutter leave ten text cells, with three rows to edit.
    if (resizeterm(6, 16) == ERR) return false;
    const auto draw = [&] { return render_draw(buf, cfg, nullptr, MODE_INSERT, "", ""); };
    auto view = draw();
    if (row_text(0).substr(6) != "1234567890" ||
        row_text(1).substr(6) != "abcdefghij" ||
        row_text(2).substr(6, 2) != "kl" || row_text(1).substr(0, 4) != "    ") return false;
    view.place_cursor(buf, cfg, 1, 9);
    if (buf.cy != 0 || buf.cx != 13) return false;
    view = draw();
    if (view.cursor_y != 1 || view.cursor_x != 9) return false;
    view.move_vertical(buf, cfg, 1);
    if (buf.cy != 0 || buf.cx != 22) return false;
    draw().move_vertical(buf, cfg, 1);
    view = draw();
    if (buf.cy != 1 || buf.cx != 2 || buf.top != 0 || buf.wrap_offset != 10 ||
        view.cursor_y != 2 || row_text(0).substr(6) != "abcdefghij") return false;
    view.move_vertical(buf, cfg, -3);
    if (buf.cy != 0 || buf.cx != 2) return false;
    buf.move_file_end();
    view = draw();
    if (view.cursor_y != 2 || row_text(1).substr(6, 5) != "a   b") return false;
    view.place_cursor(buf, cfg, 1, 10);
    if (buf.cy != 3 || buf.cx != 2) return false;
    if (buf.modified || !buf.undo_stack.empty() || buf.lines != original) return false;

    // Exact-width lines need an insertion cell at EOF, without adding blank
    // rows between other full-width lines. A tab can straddle a wrap boundary.
    buf.lines = {"1234567890", "123456789\tz", ""};
    buf.move_file_start();
    view = draw();
    if (row_text(1).substr(6, 9) != "123456789" ||
        row_text(2).substr(6, 3) != "  z") return false;
    buf.move_line_end();
    view = draw();
    if (view.cursor_y != 1 || view.cursor_x != 6) return false;
    view.move_vertical(buf, cfg, 1);
    if (buf.cy != 1 || buf.cx != 0) return false;
    view = draw();
    view.place_cursor(buf, cfg, 2, 8);
    if (buf.cy != 1 || buf.cx != 10) return false;
    if (resizeterm(9, 32) == ERR) return false;
    view = draw();
    if (view.cursor_y != 1 || view.cursor_x != 18) return false;

    cfg.line_numbers = false;
    // A tab wider than the viewport must never trap vertical movement.
    if (resizeterm(9, 4) == ERR) return false;
    cfg.tab_width = 16;
    buf.lines = {"\tx"};
    buf.move_file_start();
    draw().move_vertical(buf, cfg, 1);
    if (buf.cx != 1) return false;
    draw().move_vertical(buf, cfg, -1);
    if (buf.cx != 0) return false;

    if (resizeterm(9, 32) == ERR) return false;
    buf.lines = {std::string(301, 'a')};
    buf.move_file_end();
    view = draw();
    if (view.cursor_y != 5 || view.cursor_x != 13 || buf.wrap_offset != 128)
        return false;
    view.move_vertical(buf, cfg, -6);
    if (buf.cy != 0 || buf.cx != 109) return false;
    cfg.soft_wrap = false;
    view = draw();
    return view.cursor_y == 0 && view.cursor_x == 31 && buf.left == 78 &&
           buf.wrap_offset == 0 && !buf.modified && buf.undo_stack.empty();
}

static bool render_failure(int line) {
    std::cerr << "  assertion at render_test.cpp:" << line << '\n';
    return false;
}

static bool test_unwrapped_cursor() {
    Config cfg;
    cfg.line_numbers = cfg.auto_indent = cfg.syntax_on = cfg.expand_tab =
        cfg.hard_wrap = cfg.soft_wrap = cfg.mouse = false;
    Buffer buf;
    buf.lines = {"Allowed.doctypes = none", "\tAllowed.doctypes = none", "next"};
    if (resizeterm(8, 40) == ERR) return render_failure(__LINE__);
    const auto draw = [&] { return render_draw(buf, cfg, nullptr, MODE_INSERT, "", ""); };
    buf.move_line_end();
    auto view = draw();
    if (view.cursor_x != 23 || view.cursor_y != 0) return render_failure(__LINE__);
    buf.backspace();
    view = draw();
    if (buf.line() != "Allowed.doctypes = non" || view.cursor_x != 22 ||
        row_text(0).substr(0, 22) != buf.line()) return render_failure(__LINE__);
    view.place_cursor(buf, cfg, 1, 21);
    if (buf.cy != 1 || buf.cx != 18) return render_failure(__LINE__);
    buf.move_line_end();
    view = draw();
    if (view.cursor_x != 27 || row_text(1).substr(0, 27) !=
        "    Allowed.doctypes = none") return render_failure(__LINE__);
    if (resizeterm(8, 12) == ERR) return render_failure(__LINE__);
    view = draw();
    if (view.cursor_x != 11 || buf.left != 16) return render_failure(__LINE__);
    buf.backspace();
    view = draw();
    if (view.cursor_x != 10 || row_text(1).substr(0, 10) != "ypes = non") return render_failure(__LINE__);
    if (resizeterm(8, 40) == ERR) return render_failure(__LINE__);
    buf.move_file_start();
    buf.lines[0] = u8"aé界b";
    buf.move_line_end();
    view = draw();
    if (std::setlocale(LC_CTYPE, nullptr) && MB_CUR_MAX > 1 &&
        view.cursor_x != 5) return render_failure(__LINE__);
    return true;
}

static bool test_paste_protocol(int input_write_fd) {
    // Exercise ncurses' actual input path, not ungetch(), which bypasses
    // newline translation. Include both literal escape text and control bytes.
    raw();
    noecho();
    // A pipe cannot enter termios raw mode. Retain eight-bit input as raw()
    // does on a real TTY, rather than testing the pipe's seven-bit default.
    if (meta(stdscr, TRUE) == ERR) return render_failure(__LINE__);
    nl();
    keypad(stdscr, TRUE);
    if (define_key("\033[200~", PASTE_BEGIN) == ERR) return render_failure(__LINE__);
    wtimeout(stdscr, 2000);
    const std::string data = u8"  one\r\n\t two\n    é界\033[A\030\\n\\r\rfinal";
    const std::string framed = "\033[200~" + data + "\033[201~\r";
    if (write(input_write_fd, framed.data(), framed.size()) !=
        static_cast<ssize_t>(framed.size())) return render_failure(__LINE__);
    if (getch() != PASTE_BEGIN) return render_failure(__LINE__);
    const auto pasted = read_terminal_paste();
    wtimeout(stdscr, 2000);
    const int enter = getch();
    wtimeout(stdscr, -1);
    if (!pasted || *pasted != data || enter != '\n') return render_failure(__LINE__);

    Buffer buf;
    buf.preferred_line_ending = "\r\n";
    buf.insert_text(*pasted);
    if (buf.lines != std::vector<std::string>{"  one", "\t two",
            u8"    é界\033[A\030\\n\\r", "final"} ||
        buf.line_endings != std::vector<std::string>{"\r\n", "\n", "\r\n"} ||
        buf.undo_stack.size() != 1) return render_failure(__LINE__);
    return buf.undo() && buf.lines == std::vector<std::string>{""};
}

static bool test_editing_keys(int input_write_fd) {
    register_editing_keys();
    wtimeout(stdscr, 2000);
    const std::string bytes = "\033[1;5H\033[1;5F\033[7;5~\033[8;5~"
                              "\033[1;5~\033[4;5~\033a\0336\033[3;3~\033\033[3~\033i\033u";
    if (write(input_write_fd, bytes.data(), bytes.size()) !=
        static_cast<ssize_t>(bytes.size())) return render_failure(__LINE__);
    for (int expected : {FATE_CTRL_HOME, FATE_CTRL_END, FATE_CTRL_HOME,
                         FATE_CTRL_END, FATE_CTRL_HOME, FATE_CTRL_END, FATE_MARK, FATE_COPY,
                         FATE_DELETE_REGION, FATE_DELETE_REGION, FATE_INDENT, FATE_UNINDENT})
        if (getch() != expected) return render_failure(__LINE__);
    wtimeout(stdscr, -1);
    Buffer buf;
    buf.lines = {"first", "last"};
    buf.move_file_end();
    if (buf.cy != 1 || buf.cx != 4) return render_failure(__LINE__);
    buf.move_file_start();
    return buf.cy == 0 && buf.cx == 0;
}

static bool test_selection_render() {
    Config cfg;
    cfg.line_numbers = false;
    cfg.syntax_on = false;
    Buffer buf;
    buf.lines = {"ab\tcd", "ef", ""};
    if (resizeterm(8, 12) == ERR) return render_failure(__LINE__);
    buf.cx = 1;
    buf.toggle_mark();
    buf.cy = 1; buf.cx = 1;
    auto view = render_draw(buf, cfg, nullptr, MODE_INSERT, "", "");
    if (view.cursor_y != 1 || view.cursor_x != 1 || (mvinch(0, 0) & A_REVERSE))
        return render_failure(__LINE__);
    for (int col = 1; col <= 6; ++col)
        if (!(mvinch(0, col) & A_REVERSE)) return render_failure(__LINE__);
    if (!(mvinch(1, 0) & A_REVERSE) || (mvinch(1, 1) & A_REVERSE))
        return render_failure(__LINE__);
    buf.clear_mark();
    render_draw(buf, cfg, nullptr, MODE_INSERT, "", "");
    if (mvinch(0, 1) & A_REVERSE) return render_failure(__LINE__);

    // A selected separator at the exact soft-wrap edge has its own cell.
    cfg.soft_wrap = true;
    if (resizeterm(8, 4) == ERR) return render_failure(__LINE__);
    buf.lines = {"abcd", "ef"};
    buf.move_file_start();
    buf.move_line_end();
    buf.toggle_mark();
    buf.move_right();
    view = render_draw(buf, cfg, nullptr, MODE_INSERT, "", "");
    if (view.cursor_y != 2 || view.cursor_x != 0 ||
        !(mvinch(1, 0) & A_REVERSE) || (mvinch(0, 3) & A_REVERSE))
        return render_failure(__LINE__);
    return !buf.modified && buf.undo_stack.empty();
}

static bool test_mark_tool() {
    if (resizeterm(12, 50) == ERR) return render_failure(__LINE__);
    std::string message;
    if (ungetch('\n') == ERR) return render_failure(__LINE__);
    for (int i = 0; i < 3; ++i)
        if (ungetch(KEY_DOWN) == ERR) return render_failure(__LINE__);
    const auto tool = choose_tool(message, false);
    if (tool != TextTool::MarkRegion) return render_failure(__LINE__);
    if (ungetch('y') == ERR || ungetch('\n') == ERR) return render_failure(__LINE__);
    for (int i = 0; i < 4; ++i)
        if (ungetch(KEY_DOWN) == ERR) return render_failure(__LINE__);
    return choose_tool(message, true) == TextTool::Indent;
}

static bool test_settings_layout() {
    if (resizeterm(10, 32) == ERR) return render_failure(__LINE__);
    Menu menu{{
        {"Short", "Short description."},
        {"Long", "This description occupies two lines at this exact terminal width."},
        {"Third", "Third description."},
    }};
    const auto draw = [&] {
        if (ungetch(27) == ERR) return render_failure(__LINE__);
        return menu.read_key("Settings", "Esc back") == 27;
    };
    if (!draw()) return render_failure(__LINE__);
    const auto header = row_text(0);
    const auto footer = row_text(LINES - 1);
    const auto third = row_text(3);
    if (ungetch(27) == ERR || ungetch(KEY_DOWN) == ERR ||
        menu.read_key("Settings", "Esc back") != 27 ||
        menu.selected != 1 || row_text(0) != header ||
        row_text(LINES - 1) != footer || row_text(3) != third ||
        row_text(5).find("This description") != 0 ||
        row_text(6).find_first_not_of(' ') == std::string::npos) return render_failure(__LINE__);
    if (ungetch(27) == ERR || ungetch(KEY_UP) == ERR ||
        menu.read_key("Settings", "Esc back") != 27 ||
        menu.selected != 0 || row_text(6).find_first_not_of(' ') != std::string::npos)
        return render_failure(__LINE__);
    return row_text(0) == header && row_text(LINES - 1) == footer;
}

int main() {
    std::setlocale(LC_ALL, "");
    int input_pipe[2];
    if (pipe(input_pipe) != 0) return 1;
    std::FILE* input = fdopen(input_pipe[0], "r");
    std::FILE* output = std::tmpfile();
    if (!input || !output) return 1;
    SCREEN* screen = newterm("xterm-256color", output, input);
    if (!screen) return 1;
    palette_init();
    bool ok = true;
    const auto run = [&](const char* name, auto test) {
        if (!test()) {
            std::cerr << "FAIL: " << name << '\n';
            ok = false;
        }
    };
    run("bracketed paste protocol", [&] { return test_paste_protocol(input_pipe[1]); });
    run("modified navigation keys", [&] { return test_editing_keys(input_pipe[1]); });
    run("footer", test_footer);
    run("soft wrap", test_soft_wrap);
    run("unwrapped cursor", test_unwrapped_cursor);
    run("settings description layout", test_settings_layout);
    run("marked region rendering", test_selection_render);
    run("mark region tool", test_mark_tool);
    endwin();
    delscreen(screen);
    std::fclose(input);
    close(input_pipe[1]);
    std::fclose(output);
    if (!ok) std::cerr << "FAIL: terminal rendering\n";
    return ok ? 0 : 1;
}
