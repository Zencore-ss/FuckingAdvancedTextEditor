#include "buffer.h"
#include "config.h"
#include "nanorc.h"
#include "render.h"
#include "palette.h"
#include <ncurses.h>
#include <glob.h>
#include <sys/stat.h>
#include <locale.h>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <algorithm>
#include <vector>
#include <string>

static std::vector<Syntax> g_syntaxes;
static std::string g_last_search;
static std::string g_nanorc_status = "Syntax files have not been loaded yet.";

static void apply_mouse(const Config& cfg) {
    if (cfg.mouse)
        mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, nullptr);
    else
        mousemask(0, nullptr);
}

static bool find_forward(Buffer& buf, const std::string& q) {
    int n = buf.num_lines();
    for (int i = 0; i <= n; ++i) {
        int ln = (buf.cy + i) % n;
        size_t start = (i == 0) ? (size_t)buf.cx + 1 : 0;
        if (start > buf.lines[ln].size()) continue;
        auto pos = buf.lines[ln].find(q, start);
        if (pos != std::string::npos) {
            buf.cy = ln; buf.cx = (int)pos;
            return true;
        }
    }
    return false;
}

static bool find_backward(Buffer& buf, const std::string& q) {
    int n = buf.num_lines();
    for (int i = 0; i <= n; ++i) {
        int ln = ((buf.cy - i) % n + n) % n;
        size_t pos = std::string::npos;
        if (i == 0) {
            if (buf.cx > 0) pos = buf.lines[ln].rfind(q, (size_t)buf.cx - 1);
        } else {
            pos = buf.lines[ln].rfind(q);
        }
        if (pos != std::string::npos) {
            buf.cy = ln; buf.cx = (int)pos;
            return true;
        }
    }
    return false;
}

static void reload_nanorc(const Config& cfg) {
    g_syntaxes.clear();
    render_clear_style_cache();
    if (!cfg.syntax_on) {
        g_nanorc_status = "Syntax highlighting is disabled.";
        return;
    }

    size_t files_loaded = 0;
    if (default_nanorc_path().find('*') != std::string::npos) {
        glob_t g{};
        const int result = glob(default_nanorc_path().c_str(), 0, nullptr, &g);
        if (result == 0) {
            files_loaded = g.gl_pathc;
            for (size_t i = 0; i < g.gl_pathc; ++i) {
                auto syntaxes = load_nanorc(g.gl_pathv[i]);
                for (auto& syntax : syntaxes)
                    g_syntaxes.push_back(std::move(syntax));
            }
            globfree(&g);
        } else {
            g_nanorc_status = "No syntax files matched: " + default_nanorc_path();
            return;
        }
    } else {
        auto syntaxes = load_nanorc(default_nanorc_path());
        if (!syntaxes.empty()) files_loaded = 1;
        for (auto& syntax : syntaxes)
            g_syntaxes.push_back(std::move(syntax));
    }

    if (files_loaded == 0) {
        g_nanorc_status = "Could not read syntax file: " + default_nanorc_path();
    } else if (g_syntaxes.empty()) {
        g_nanorc_status = "Read " + std::to_string(files_loaded) +
            " file(s), but found no syntax definitions.";
    } else {
        g_nanorc_status = "Loaded " + std::to_string(g_syntaxes.size()) +
            " syntax definitions from " + std::to_string(files_loaded) + " file(s).";
    }
}

static bool prompt_line(const std::string& label, std::string& out) {
    int H, W; getmaxyx(stdscr, H, W);
    int y = H - 2;
    int p = get_pair(FATE_PEACH, FATE_BASE);
    out.clear();
    while (true) {
        attron(COLOR_PAIR(p));
        mvhline(y, 0, ' ', W);
        mvaddstr(y, 0, (label + out).c_str());
        attroff(COLOR_PAIR(p));
        move(y, std::min<int>(label.size() + out.size(), W - 1));
        refresh();

        int ch = getch();
        if (ch == 27 || ch == 3) return false;
        if (ch == '\n' || ch == '\r') return true;
        if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (!out.empty()) out.pop_back();
        } else if (ch >= 32 && ch < 127) {
            out += (char)ch;
        }
    }
}

static bool save_buffer(Buffer& buf, std::string& message) {
    std::string name = buf.filename;
    if (name.empty() && (!prompt_line("Save as: ", name) || name.empty())) {
        message = "Save cancelled";
        return false;
    }
    if (!buf.save(name)) {
        const int error = errno;
        message = std::string("Save failed: ") + std::strerror(error) + " (" + name + ")";
        return false;
    }
    message = "Saved " + buf.filename;
    return true;
}

static void inherit_indent(Buffer& buf, const Config& cfg, int src_line) {
    if (!cfg.auto_indent) return;
    if (src_line < 0 || src_line >= buf.num_lines()) return;
    std::string indent;
    for (char c : buf.lines[src_line]) {
        if (c == ' ' || c == '\t') indent += c;
        else break;
    }
    for (char c : indent) buf.insert_char(c);
}

static void hard_wrap_line(Buffer& buf, const Config& cfg) {
    if (!cfg.hard_wrap || cfg.text_width < 8) return;
    std::string& l = buf.lines[buf.cy];
    if ((int)l.size() <= cfg.text_width) return;
    int brk = -1;
    for (int i = cfg.text_width; i > 0; --i) {
        if (l[i] == ' ' || l[i] == '\t') { brk = i; break; }
    }
    if (brk <= 0) return;
    int cursor_old = buf.cx;
    std::string tail = l.substr(brk + 1);
    l.resize(brk);
    buf.lines.insert(buf.lines.begin() + buf.cy + 1, tail);
    buf.cy += 1;
    buf.cx = cursor_old > brk ? cursor_old - brk - 1 : 0;
    buf.modified = true;
}

static std::string run_tool(Buffer& buf, const Config& cfg, TextTool tool) {
    if (!buf.apply_tool(tool, cfg.tab_width)) return "No changes";
    if (tool == TextTool::Entab) return "Leading spaces converted to tabs";
    if (tool == TextTool::Detab) return "Tabs converted to spaces";
    return "Trailing whitespace removed";
}

static std::vector<std::string> wrap_text(const std::string& text, int width) {
    std::vector<std::string> lines;
    if (width < 1) return lines;

    size_t pos = 0;
    while (pos < text.size()) {
        while (pos < text.size() && text[pos] == ' ') ++pos;
        if (pos >= text.size()) break;

        size_t end = std::min(pos + static_cast<size_t>(width), text.size());
        if (end < text.size()) {
            size_t split = text.rfind(' ', end);
            if (split != std::string::npos && split >= pos)
                end = split;
        }
        if (end == pos) end = std::min(pos + static_cast<size_t>(width), text.size());

        lines.push_back(text.substr(pos, end - pos));
        pos = end;
    }
    if (lines.empty()) lines.emplace_back();
    return lines;
}

static void show_help() {
    static const std::vector<std::string> text = {
        "INSERT mode (default):",
        "  ^S              Save",
        "  ^X              Close buffer (^X again discards edits)",
        "  ^K              Cut line",
        "  ^U              Paste line",
        "  ^F              Search",
        "  ^G              This help (any mode)",
        "  F2              Settings and buffer tools (any mode)",
        "  F2 > Soft wrap  Wrap the display without editing the file",
        "  Esc             Enter NORMAL mode",
        "  Tab             Insert spaces or a tab, per settings",
        "",
        "NORMAL mode (after Esc):",
        "  i a A I o O     Enter INSERT mode",
        "  h j k l         Move cursor",
        "  w b             Word forward / backward",
        "  0 $             Line start / end",
        "  gg G            File start / end",
        "  x               Delete character",
        "  dd              Cut line",
        "  yy              Copy line",
        "  p               Paste line",
        "  u               Undo",
        "  ^R              Redo",
        "  ^S ^X ^F        Save / Exit / Search (work here too)",
        "  n N             Next / previous search match",
        "",
        "Commands (: prompt):",
        "  :w              Save (prompts for a name if needed)",
        "  :q              Close if saved",
        "  :q!             Discard edits and close this buffer",
        "  :wq  :x         Close only after a successful save",
        "  :e <file>       Open file (no argument reloads)",
        "  :e!             Discard changes and reload",
        "  :syntax on|off  Toggle syntax highlighting",
        "  :syntax <name>  Force syntax (auto = detect again)",
        "  :entab          Convert indentation to tabs",
        "  :detab          Expand every tab to spaces",
        "  :trim           Remove trailing whitespace",
        "  :config         Settings menu",
        "  :help           This help",
        "",
        "Buffers (fate file1 file2 ...):",
        "  Alt+Right / ^N  Next buffer (also F3)",
        "  Alt+Left / ^P   Previous buffer (also F4)",
        "  :n  :prev       Same via the : prompt",
        "  ^X  :q          Close current buffer (quit on the last)",
        "",
        "q or Esc closes help. j/k or Up/Down scroll vertically.",
        "PgUp/PgDn move by page. Ctrl-C cancels.",
    };

    int top = 0;
    int last_width = 0;
    std::vector<std::string> rows;
    std::vector<int> source_lines;
    bool running = true;
    while (running) {
        int H, W;
        getmaxyx(stdscr, H, W);
        int wh = H - 2;
        int ww = W - 2;
        if (wh > 24) wh = 24;
        if (ww > 76) ww = 76;

        if (wh < 6 || ww < 16) {
            erase();
            mvaddnstr(0, 0, "Terminal too small for help. Resize or press q to close.", W);
            refresh();
            int ch = getch();
            if (ch == 'q' || ch == 27 || ch == 3) running = false;
            continue;
        }

        const int width = ww - 2;
        if (width != last_width) {
            // Keep the top help entry in view when the keyboard changes size.
            const int anchor = source_lines.empty() ? 0 : source_lines[top];
            rows.clear();
            source_lines.clear();
            for (int i = 0; i < static_cast<int>(text.size()); ++i) {
                if (i == anchor) top = static_cast<int>(rows.size());
                std::string entry = text[i];
                if (width < 48 && entry.compare(0, 2, "  ") == 0) {
                    // Collapse alignment padding, keeping every word of the entry.
                    const auto separator = entry.find("  ", 2);
                    if (separator != std::string::npos)
                        entry.replace(separator, entry.find_first_not_of(' ', separator) - separator, "  ");
                }
                for (const auto& part : wrap_text(entry, width)) {
                    rows.push_back(part);
                    source_lines.push_back(i);
                }
            }
            last_width = width;
        }
        const int visible_rows = wh - 2;
        const int max_top = std::max(0, static_cast<int>(rows.size()) - visible_rows);
        top = std::min(top, max_top);

        int wy = (H - wh) / 2;
        int wx = (W - ww) / 2;
        WINDOW* win = newwin(wh, ww, wy, wx);
        if (!win) return;
        keypad(win, TRUE);
        wbkgd(win, COLOR_PAIR(get_pair(FATE_TEXT, FATE_SURFACE)));
        werase(win);
        box(win, 0, 0);

        int title_pair = get_pair(FATE_MAUVE, FATE_SURFACE);
        wattron(win, COLOR_PAIR(title_pair) | A_BOLD);
        mvwaddstr(win, 0, 2, " fate help ");
        wattroff(win, COLOR_PAIR(title_pair) | A_BOLD);

        for (int row = 1; row < wh - 1; ++row) {
            int i = top + row - 1;
            if (i >= static_cast<int>(rows.size())) break;
            mvwaddnstr(win, row, 1, rows[i].c_str(), width);
        }
        mvwaddstr(win, wh - 1, 2, width >= 23 ? " j/k scroll  q close " : " q close ");
        wrefresh(win);

        int ch = wgetch(win);
        delwin(win);
        if (ch == 27 || ch == 'q' || ch == 3) running = false;
        else if (ch == KEY_UP || ch == 'k') { if (top > 0) --top; }
        else if (ch == KEY_DOWN || ch == 'j') { if (top < max_top) ++top; }
        else if (ch == KEY_PPAGE) top = std::max(0, top - visible_rows);
        else if (ch == KEY_NPAGE) top = std::min(max_top, top + visible_rows);
        else if (ch == KEY_HOME) top = 0;
        else if (ch == KEY_END) top = max_top;
        else if (ch == KEY_RESIZE) {
            clearok(stdscr, TRUE);
            erase();
            refresh();
        }
    }
    touchwin(stdscr);
    refresh();
}

static void config_menu(Config& cfg, Buffer& buf, std::string& message) {
    enum { SoftWrap = 6, TextWidth, SyntaxChoice, Mouse, ReloadSyntax,
           Entab, Detab, Trim, SaveSettings, CloseMenu, N };
    const char* items[] = {
        "Tab width",
        "Line numbers",
        "Auto-indent",
        "Syntax highlighting",
        "Tab key inserts",
        "Hard wrap",
        "Soft wrap",
        "Text width",
        "Syntax",
        "Mouse",
        "Reload nanorc",
        "Tools / Entab",
        "Tools / Detab",
        "Tools / Trim",
        "Save settings",
        "Close",
    };
    const char* descriptions[] = {
        "Number of columns inserted by a Tab when spaces are selected.",
        "Show or hide the line-number gutter beside the document.",
        "Copy leading whitespace when creating a new line.",
        "Enable or disable syntax matching and color highlighting.",
        "Choose spaces or a literal tab character for the Tab key.",
        "Split document lines at the configured text width while editing.",
        "Display long lines across rows without inserting line breaks. Hard wrap is independent.",
        "Column limit for hard wrapping. Soft wrap uses the screen width.",
        "Select a loaded syntax definition, or Auto for filename detection.",
        "Enable or disable mouse reporting and pointer navigation.",
        "Reload syntax definitions from the application syntax directory.",
        "Convert indentation to tabs in the entire current buffer.",
        "Expand every tab to spaces in the entire current buffer.",
        "Remove trailing spaces and tabs from the entire current buffer.",
        "Write the current settings to ~/.config/fate/fate.conf.",
        "Close this menu and return to the editor.",
    };
    static_assert(sizeof(items) / sizeof(*items) == N);
    static_assert(sizeof(descriptions) / sizeof(*descriptions) == N);
    bool confirm_tool = false;
    int sel = 0;
    int top = 0;
    std::string feedback;
    bool running = true;

    while (running) {
        int H, W;
        getmaxyx(stdscr, H, W);
        const int mw = std::min(58, W - 2);
        if (mw < 30 || H < 9) {
            erase();
            mvaddnstr(0, 0, "Terminal too small for settings. Resize or press q to close.", W);
            refresh();
            const int ch = getch();
            if (ch == 'q' || ch == 27 || ch == 3) running = false;
            continue;
        }

        const int detail_width = mw - 2;
        const std::string detail = feedback.empty()
            ? descriptions[sel] : feedback;
        const std::vector<std::string> detail_lines = wrap_text(detail, detail_width);
        const int detail_rows = static_cast<int>(detail_lines.size());
        const int max_height = H - 2;
        const int visible_rows = std::min<int>(N, max_height - detail_rows - 5);
        if (visible_rows < 1) {
            erase();
            mvaddnstr(0, 0, "Terminal too small to display settings and full descriptions.", W);
            mvaddnstr(1, 0, "Resize or press q to close.", W);
            refresh();
            const int ch = getch();
            if (ch == 'q' || ch == 27 || ch == 3) running = false;
            continue;
        }

        const int mh = visible_rows + detail_rows + 5;
        if (sel < top) top = sel;
        if (sel >= top + visible_rows) top = sel - visible_rows + 1;
        top = std::max(0, std::min(top, N - visible_rows));

        const int my = (H - mh) / 2;
        const int mx = (W - mw) / 2;
        WINDOW* win = newwin(mh, mw, my, mx);
        if (!win) return;
        keypad(win, TRUE);
        wbkgd(win, COLOR_PAIR(get_pair(FATE_TEXT, FATE_SURFACE)));
        werase(win);
        box(win, 0, 0);

        const int title_pair = get_pair(FATE_MAUVE, FATE_SURFACE);
        wattron(win, COLOR_PAIR(title_pair) | A_BOLD);
        mvwaddstr(win, 0, 2, " fate settings ");
        wattroff(win, COLOR_PAIR(title_pair) | A_BOLD);

        for (int row = 0; row < visible_rows; ++row) {
            const int i = top + row;
            if (i >= N) break;
            const int y = row + 1;
            const int pair = (i == sel)
                ? get_pair(FATE_BASE, FATE_LAVENDER)
                : get_pair(FATE_TEXT, FATE_SURFACE);
            wattron(win, COLOR_PAIR(pair));
            std::string label = (i == sel) ? "▶ " : "  ";
            label += items[i];
            mvwaddnstr(win, y, 1, label.c_str(), mw - 2);
            wattroff(win, COLOR_PAIR(pair));

            std::string val;
            if (i == 0) val = std::to_string(cfg.tab_width);
            if (i == 1) val = cfg.line_numbers ? "[on]" : "[off]";
            if (i == 2) val = cfg.auto_indent ? "[on]" : "[off]";
            if (i == 3) val = cfg.syntax_on ? "[on]" : "[off]";
            if (i == 4) val = cfg.expand_tab ? "[spaces]" : "[tab char]";
            if (i == 5) val = cfg.hard_wrap ? "[on]" : "[off]";
            if (i == SoftWrap) val = cfg.soft_wrap ? "[on]" : "[off]";
            if (i == TextWidth) val = std::to_string(cfg.text_width);
            if (i == SyntaxChoice) val = cfg.syntax_name.empty() ? "[auto]"
                              : "[" + cfg.syntax_name + "]";
            if (i == Mouse) val = cfg.mouse ? "[on]" : "[off]";
            if (!val.empty() && static_cast<int>(val.size()) < mw - 3) {
                const int vp = get_pair(FATE_TEAL, FATE_SURFACE);
                wattron(win, COLOR_PAIR(vp) | A_BOLD);
                mvwaddnstr(win, y, mw - 2 - static_cast<int>(val.size()),
                           val.c_str(), static_cast<int>(val.size()));
                wattroff(win, COLOR_PAIR(vp) | A_BOLD);
            }
        }

        const int divider_y = visible_rows + 1;
        mvwhline(win, divider_y, 1, ACS_HLINE, mw - 2);

        const int detail_pair = get_pair(FATE_SUBTEXT, FATE_SURFACE);
        wattron(win, COLOR_PAIR(detail_pair));
        for (int row = 0; row < detail_rows; ++row)
            mvwaddnstr(win, visible_rows + 2 + row, 1,
                       detail_lines[row].c_str(), detail_width);
        wattroff(win, COLOR_PAIR(detail_pair));

        const std::string keys = confirm_tool ? "y apply  other key cancel"
            : detail_width >= 42
            ? "Arrows move/change  Enter apply  Esc close"
            : "Arrows  Enter OK  Esc close";
        const int hint_pair = get_pair(FATE_PEACH, FATE_SURFACE);
        wattron(win, COLOR_PAIR(hint_pair));
        mvwaddnstr(win, mh - 2, 1, keys.c_str(), detail_width);
        wattroff(win, COLOR_PAIR(hint_pair));
        touchwin(stdscr);
        wnoutrefresh(stdscr);
        wrefresh(win);

        const int ch = wgetch(win);
        delwin(win);
        if (confirm_tool && ch != KEY_RESIZE) {
            confirm_tool = false;
            if (ch == 'y' || ch == 'Y') {
                const auto tool = sel == Entab ? TextTool::Entab
                                : sel == Detab ? TextTool::Detab : TextTool::Trim;
                message = run_tool(buf, cfg, tool);
                break;
            }
            feedback = "Tool cancelled";
            message = feedback;
            continue;
        }
        if (ch == 27 || ch == 'q' || ch == 3) running = false;
        else if (ch == KEY_RESIZE) {
            clearok(stdscr, TRUE);
            erase();
            refresh();
        }
        else if (ch == KEY_UP) { sel = (sel - 1 + N) % N; feedback.clear(); }
        else if (ch == KEY_DOWN) { sel = (sel + 1) % N; feedback.clear(); }
        else if (ch == KEY_LEFT || ch == KEY_RIGHT) {
            const int dir = (ch == KEY_RIGHT) ? 1 : -1;
            if (sel == 0) {
                cfg.tab_width += dir;
                cfg.tab_width = std::max(1, std::min(16, cfg.tab_width));
                feedback = "Tab width: " + std::to_string(cfg.tab_width);
            }
            if (sel == TextWidth) {
                cfg.text_width += 4 * dir;
                cfg.text_width = std::max(8, std::min(512, cfg.text_width));
                feedback = "Text width: " + std::to_string(cfg.text_width);
            }
            if (sel == SyntaxChoice) {
                std::vector<std::string> names{""};
                for (const auto& syntax : g_syntaxes)
                    if (!syntax.name.empty() &&
                        std::find(names.begin(), names.end(), syntax.name) == names.end())
                        names.push_back(syntax.name);
                size_t idx = 0;
                for (size_t k = 0; k < names.size(); ++k)
                    if (names[k] == cfg.syntax_name) { idx = k; break; }
                idx = (idx + names.size() + dir) % names.size();
                cfg.syntax_name = names[idx];
                feedback = "Syntax: " + (cfg.syntax_name.empty() ? std::string("Auto")
                                                                   : cfg.syntax_name);
            }
        }
        else if (ch == '\n' || ch == KEY_ENTER) {
            switch (sel) {
            case 1:
                cfg.line_numbers = !cfg.line_numbers;
                feedback = std::string("Line numbers ") + (cfg.line_numbers ? "enabled" : "disabled");
                break;
            case 2:
                cfg.auto_indent = !cfg.auto_indent;
                feedback = std::string("Auto-indent ") + (cfg.auto_indent ? "enabled" : "disabled");
                break;
            case 3:
                cfg.syntax_on = !cfg.syntax_on;
                reload_nanorc(cfg);
                feedback = cfg.syntax_on && !g_syntaxes.empty()
                    ? "Syntax highlighting enabled" : g_nanorc_status;
                break;
            case 4:
                cfg.expand_tab = !cfg.expand_tab;
                feedback = std::string("Tab inserts ") + (cfg.expand_tab ? "spaces" : "a tab character");
                break;
            case 5:
                cfg.hard_wrap = !cfg.hard_wrap;
                feedback = std::string("Hard wrap ") + (cfg.hard_wrap ? "enabled" : "disabled");
                break;
            case SoftWrap:
                cfg.soft_wrap = !cfg.soft_wrap;
                feedback = cfg.soft_wrap ? "Soft wrap enabled" : "Soft wrap disabled";
                if (cfg.hard_wrap) feedback += ". Hard wrap still edits lines.";
                break;
            case Mouse:
                cfg.mouse = !cfg.mouse;
                feedback = std::string("Mouse support ") + (cfg.mouse ? "enabled" : "disabled");
                break;
            case ReloadSyntax:
                reload_nanorc(cfg);
                feedback = g_nanorc_status;
                break;
            case Entab:
            case Detab:
            case Trim:
                confirm_tool = true;
                feedback = std::string(items[sel]) + " - " + descriptions[sel] + " Apply now?";
                break;
            case SaveSettings:
                feedback = save_config(cfg) ? "Settings saved to ~/.config/fate/fate.conf"
                                             : "Could not save settings. Check the account home and permissions.";
                break;
            case CloseMenu:
                running = false;
                break;
            }
        }
        if (!confirm_tool && !feedback.empty()) message = feedback;
    }
    apply_mouse(cfg);
    touchwin(stdscr);
    refresh();
}

static void close_buffer(std::vector<Buffer>& buffers, size_t& cur, bool& running) {
    buffers.erase(buffers.begin() + cur);
    if (buffers.empty()) { running = false; return; }
    if (cur >= buffers.size()) cur = buffers.size() - 1;
}

int main(int argc, char** argv) {
    setlocale(LC_ALL, "");
    initscr();
    raw();
    noecho();
    keypad(stdscr, TRUE);
    set_escdelay(25);
    // Let ncurses decode Termux/xterm modified arrows before handling Esc.
    define_key("\033[1;3C", KEY_F(3));
    define_key("\033[1;3D", KEY_F(4));
    curs_set(1);
    palette_init();
    bkgd(COLOR_PAIR(get_pair(FATE_TEXT, FATE_BASE)));

    std::vector<Buffer> buffers;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        struct stat st;
        bool is_dir = stat(arg.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
        if (is_dir) continue;
        if (arg.find_first_of("*?[") != std::string::npos) {
            glob_t g{};
            if (glob(arg.c_str(), 0, nullptr, &g) == 0 && g.gl_pathc > 0) {
                for (size_t k = 0; k < g.gl_pathc; ++k) {
                    std::string p = g.gl_pathv[k];
                    struct stat pst;
                    if (stat(p.c_str(), &pst) == 0 && S_ISDIR(pst.st_mode)) continue;
                    Buffer b;
                    if (!b.load(p)) b.filename = p;
                    buffers.push_back(std::move(b));
                }
                globfree(&g);
                continue;
            }
            globfree(&g);
        }
        Buffer b;
        if (!b.load(arg)) b.filename = arg;
        buffers.push_back(std::move(b));
    }
    if (buffers.empty()) buffers.push_back(Buffer());

    Config cfg = load_config();
    apply_mouse(cfg);
    reload_nanorc(cfg);

    Mode mode = MODE_INSERT;
    std::string message = "Welcome to FATE  ·  ^S save  ·  ^X exit  ·  F2 config";
    if (buffers.size() > 1)
        message = std::to_string(buffers.size()) + " files  ·  ^N next  ^P previous  ·  ^X closes one";
    std::string prompt;

    bool running = true;
    bool confirm_discard = false;
    size_t cur = 0;
    while (running) {
        Buffer& buf = buffers[cur];
        int H, W; getmaxyx(stdscr, H, W);
        const int edit_h = std::max(0, H - 3);

        const Syntax* active = nullptr;
        if (cfg.syntax_on) {
            if (!cfg.syntax_name.empty())
                for (const auto& s : g_syntaxes)
                    if (s.name == cfg.syntax_name) { active = &s; break; }
            if (!active)
                active = pick_syntax(g_syntaxes, buf.filename,
                                          buf.lines.empty() ? "" : buf.lines.front());
        }

        if (confirm_discard)
            message = W >= 40 ? "Unsaved! ^X discard  ^S save  Esc cancel"
                              : "^X discard  ^S save  Esc cancel";
        const auto view = render_draw(buf, cfg, active, mode, prompt, message,
                                      (int)cur, (int)buffers.size());
        prompt.clear();

        int ch = getch();
        if (ch == KEY_RESIZE) continue;
        if (confirm_discard) {
            confirm_discard = false;
            if (ch == 24) {
                close_buffer(buffers, cur, running);
                message = "Changes discarded";
                continue;
            }
            if (ch != 19) {
                message = "Close cancelled";
                continue;
            }
        }
        if (ch == 24) {                                        // ^X
            if (buf.modified) confirm_discard = true;
            else {
                close_buffer(buffers, cur, running);
                message.clear();
            }
            continue;
        }
        if (ch == KEY_F(2)) { config_menu(cfg, buf, message); continue; }
        if (ch == KEY_F(3) || ch == 14) {                      // Alt+Right / ^N
            cur = (cur + 1) % buffers.size();
            message = "Buffer " + std::to_string(cur + 1) + "/" +
                      std::to_string(buffers.size()) + ": " + buffers[cur].filename;
            continue;
        }
        if (ch == KEY_F(4) || ch == 16) {                      // Alt+Left / ^P
            cur = (cur + buffers.size() - 1) % buffers.size();
            message = "Buffer " + std::to_string(cur + 1) + "/" +
                      std::to_string(buffers.size()) + ": " + buffers[cur].filename;
            continue;
        }
        if (ch == 7) { show_help(); continue; }

        if (ch == KEY_MOUSE) {
            MEVENT ev;
            if (getmouse(&ev) == OK) {
                if (ev.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED)) {
                    view.place_cursor(buf, cfg, ev.y, ev.x);
                } else if (ev.bstate & BUTTON4_PRESSED) {
                    view.move_vertical(buf, cfg, -3);
                } else if (ev.bstate & BUTTON5_PRESSED) {
                    view.move_vertical(buf, cfg, 3);
                }
            }
            continue;
        }

        if (ch == 27) {
            timeout(25);
            int c2 = getch();
            timeout(-1);
            if (mode == MODE_INSERT) { mode = MODE_NORMAL; message = "-- NORMAL --"; }
            if (c2 != ERR) ungetch(c2);
            continue;
        }

        if (ch == 19) {                                        // ^S
            save_buffer(buf, message);
            continue;
        }

        if (mode == MODE_INSERT) {
            if (ch == 11) { buf.push_undo(); buf.cut_line();   message = "Line cut";   continue; }
            if (ch == 21) { buf.push_undo(); buf.paste_clip(); message = "Pasted";     continue; }
            if (ch == 6)  {                                    // ^F
                std::string q;
                if (prompt_line("Search: ", q) && !q.empty()) {
                    g_last_search = q;
                    if (!find_forward(buf, q))
                        message = "Not found: " + q;
                }
                continue;
            }
            if (ch == KEY_BACKSPACE || ch == 127 || ch == 8 || ch == KEY_DC ||
                ch == '\t' || (ch >= 32 && ch < 127) || ch == '\n' || ch == '\r')
                buf.push_undo();
            if      (ch == KEY_UP)     view.move_vertical(buf, cfg, -1);
            else if (ch == KEY_DOWN)   view.move_vertical(buf, cfg, 1);
            else if (ch == KEY_LEFT)   buf.move_left();
            else if (ch == KEY_RIGHT)  buf.move_right();
            else if (ch == KEY_HOME)   buf.move_line_start();
            else if (ch == KEY_END)    buf.move_line_end();
            else if (ch == KEY_PPAGE)  view.move_vertical(buf, cfg, -edit_h);
            else if (ch == KEY_NPAGE)  view.move_vertical(buf, cfg, edit_h);
            else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) buf.backspace();
            else if (ch == KEY_DC)     buf.delete_char();
            else if (ch == '\t') {
                if (cfg.expand_tab)
                    for (int i = 0; i < cfg.tab_width; ++i)
                        buf.insert_char(' ');
                else
                    buf.insert_char('\t');
                hard_wrap_line(buf, cfg);
            }
            else if (ch >= 32 && ch < 127) { buf.insert_char(ch); hard_wrap_line(buf, cfg); }
            else if (ch == '\n' || ch == '\r') {
                buf.insert_newline();
                inherit_indent(buf, cfg, buf.cy - 1);
            }
        }
        else if (mode == MODE_NORMAL) {
            switch (ch) {
            case 6: {
                std::string q;
                if (prompt_line("Search: ", q) && !q.empty()) {
                    g_last_search = q;
                    if (!find_forward(buf, q))
                        message = "Not found: " + q;
                }
                break;
            }
            case 'i': mode = MODE_INSERT; message = "-- INSERT --"; break;
            case 'a': buf.move_right();     mode = MODE_INSERT; break;
            case 'A': buf.move_line_end();  mode = MODE_INSERT; break;
            case 'I': buf.move_line_start();mode = MODE_INSERT; break;
            case 'o': buf.push_undo(); buf.move_line_end();  buf.insert_newline();
                      inherit_indent(buf, cfg, buf.cy - 1);
                      mode = MODE_INSERT; break;
            case 'O': buf.push_undo(); buf.move_line_start();buf.insert_newline();
                      buf.move_up();
                      inherit_indent(buf, cfg, buf.cy + 1);
                      buf.move_line_end();  mode = MODE_INSERT; break;
            case 'h': buf.move_left();      break;
            case 'j': view.move_vertical(buf, cfg, 1); break;
            case 'k': view.move_vertical(buf, cfg, -1); break;
            case 'l': buf.move_right();     break;
            case 'w': buf.move_word_right();break;
            case 'b': buf.move_word_left(); break;
            case '0': buf.move_line_start();break;
            case '$': buf.move_line_end();  break;
            case 'G': buf.move_file_end();  break;
            case 'g': { int c2 = getch(); if (c2 == 'g') buf.move_file_start(); } break;
            case 'x': buf.push_undo(); buf.delete_char();    break;
            case 'd': { int c2 = getch(); if (c2 == 'd') {
                            buf.push_undo(); buf.cut_line(); } } break;
            case 'y': { int c2 = getch(); if (c2 == 'y')
                            buf.clipboard = buf.line(); } break;
            case 'p': buf.push_undo(); buf.paste_clip();     break;
            case 'u': message = buf.undo() ? "Undo" : "Nothing to undo"; break;
            case 18:  message = buf.redo() ? "Redo" : "Nothing to redo"; break;
            case 'n': if (g_last_search.empty()) message = "No previous search";
                      else if (!find_forward(buf, g_last_search))
                          message = "Not found: " + g_last_search;
                      break;
            case 'N': if (g_last_search.empty()) message = "No previous search";
                      else if (!find_backward(buf, g_last_search))
                          message = "Not found: " + g_last_search;
                      break;
            case ':': {
                std::string cmd;
                if (prompt_line(":", cmd)) {
                    if (cmd == "q" || cmd == "q!") {
                        if (buf.modified && cmd == "q")
                            message = "Unsaved! :w save  :q! discard";
                        else {
                            close_buffer(buffers, cur, running);
                            message.clear();
                        }
                    } else if (cmd == "w" || cmd == "wq" || cmd == "x") {
                        if (save_buffer(buf, message) && cmd != "w")
                            close_buffer(buffers, cur, running);
                    } else if (cmd == "n") {
                        cur = (cur + 1) % buffers.size();
                        message = "Buffer " + std::to_string(cur + 1) + "/" +
                                  std::to_string(buffers.size()) + ": " +
                                  buffers[cur].filename;
                    } else if (cmd == "prev") {
                        cur = (cur + buffers.size() - 1) % buffers.size();
                        message = "Buffer " + std::to_string(cur + 1) + "/" +
                                  std::to_string(buffers.size()) + ": " +
                                  buffers[cur].filename;
                    } else if (cmd == "help") show_help();
                    else if (cmd == "config") config_menu(cfg, buf, message);
                    else if (cmd == "syntax on") {
                        cfg.syntax_on = true;
                        reload_nanorc(cfg);
                        message = "Syntax highlighting on";
                    }
                    else if (cmd == "syntax off") {
                        cfg.syntax_on = false;
                        reload_nanorc(cfg);
                        message = "Syntax highlighting off";
                    }
                    else if (cmd == "syntax auto") {
                        cfg.syntax_name = "";
                        message = "Syntax: auto-detect";
                    }
                    else if (cmd.rfind("syntax ", 0) == 0) {
                        std::string name = cmd.substr(7);
                        size_t a = name.find_first_not_of(" \t");
                        name = (a == std::string::npos) ? "" : name.substr(a);
                        bool found = false;
                        for (const auto& s : g_syntaxes)
                            if (s.name == name) { found = true; break; }
                        if (found) {
                            cfg.syntax_name = name;
                            message = "Syntax: " + name;
                        } else {
                            message = "Unknown syntax: " + name;
                        }
                    }
                    else if (cmd == "trim") message = run_tool(buf, cfg, TextTool::Trim);
                    else if (cmd == "detab") message = run_tool(buf, cfg, TextTool::Detab);
                    else if (cmd == "entab") message = run_tool(buf, cfg, TextTool::Entab);
                    else if (cmd == "e" || cmd == "e!" ||
                             cmd.rfind("e ", 0) == 0 || cmd.rfind("e! ", 0) == 0) {
                        bool force = (cmd == "e!" || cmd.rfind("e! ", 0) == 0);
                        std::string name;
                        if (cmd.size() > 2) {
                            name = cmd.substr(force ? 3 : 2);
                            size_t a = name.find_first_not_of(" \t");
                            name = (a == std::string::npos) ? "" : name.substr(a);
                        }
                        if (name.empty()) {
                            if (buf.filename.empty())
                                message = "No file name";
                            else if (buf.modified && !force)
                                message = "No write since last change (use :e!)";
                            else if (buf.load(buf.filename))
                                message = "Reloaded " + buf.filename;
                            else
                                message = "Unable to open " + buf.filename;
                        } else {
                            if (buf.modified && !force)
                                message = "No write since last change (use :e! " + name + ")";
                            else if (buf.load(name))
                                message = "Opened " + name;
                            else
                                message = "Unable to open " + name;
                        }
                    }
                    else if (!cmd.empty() && cmd[0] == '/') {
                        std::string q = cmd.substr(1);
                        if (!q.empty()) {
                            g_last_search = q;
                            if (!find_forward(buf, q))
                                message = "Not found: " + q;
                        }
                    }
                }
                break;
            }
            }
        }
    }

    endwin();
    save_config(cfg);
    return 0;
}
