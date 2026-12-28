#include "buffer.h"
#include "config.h"
#include "nanorc.h"
#include "render.h"
#include "palette.h"
#include "pages.h"
#include "paste.h"
#include "keys.h"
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
    int p = get_pair(FATE_PEACH, FATE_BASE);
    out.clear();
    while (true) {
        int H, W; getmaxyx(stdscr, H, W);
        if (H < 3 || W < 1) return false;
        const int y = H - 2;
        const std::string text = label + out;
        const auto start = text.size() >= static_cast<std::size_t>(W)
            ? text.size() - static_cast<std::size_t>(W) + 1 : 0;
        attron(COLOR_PAIR(p));
        mvhline(y, 0, ' ', W);
        mvaddnstr(y, 0, text.c_str() + start, W - 1);
        attroff(COLOR_PAIR(p));
        move(y, static_cast<int>(text.size() - start));
        refresh();

        int ch = getch();
        if (ch == PASTE_BEGIN) {
            const auto pasted = read_terminal_paste();
            if (pasted && std::all_of(pasted->begin(), pasted->end(),
                    [](unsigned char c) { return c >= 32 && c < 127; }))
                out += *pasted;
            continue;
        }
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
        if (error == ELOOP)
            message = "Save refused: symbolic link; open its target explicitly";
        else if (error == EMLINK)
            message = "Save refused: file has multiple hard links";
        else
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
    buf.hard_wrap(cfg.text_width);
}

static std::string toggle_mark(Buffer& buf) {
    return buf.toggle_mark() ? "Mark set; move cursor to select text" : "Mark cleared";
}
static std::string cut_text(Buffer& buf) {
    if (buf.has_mark()) return buf.cut_region() ? "Region cut" : "No marked text";
    return buf.cut_line() ? "Line cut" : "Nothing to cut";
}
static std::string copy_text(Buffer& buf) {
    if (buf.has_mark()) return buf.copy_region() ? "Region copied" : "No marked text";
    buf.copy_line();
    return "Line copied";
}

static std::string run_tool(Buffer& buf, const Config& cfg, TextTool tool) {
    if (tool == TextTool::MarkRegion) return toggle_mark(buf);
    if (tool == TextTool::Indent || tool == TextTool::Unindent) {
        const bool remove = tool == TextTool::Unindent;
        const bool region = buf.marked_region().has_value();
        if (!buf.indent_lines(remove, cfg.tab_width, cfg.expand_tab)) return "No changes";
        return std::string(region ? "Region " : "Line ") + (remove ? "unindented" : "indented");
    }
    if (!buf.apply_tool(tool, cfg.tab_width)) return "No changes";
    if (tool == TextTool::Entab) return "Leading spaces converted to tabs";
    if (tool == TextTool::Detab) return "Tabs converted to spaces";
    return "Trailing whitespace removed";
}

static void tools_menu(Buffer& buf, const Config& cfg, std::string& message) {
    if (auto tool = choose_tool(message, buf.has_mark()))
        message = run_tool(buf, cfg, *tool);
}

static void config_menu(Config& cfg, std::string& message) {
    PageCursor cursor;
    enum { SoftWrap = 6, TextWidth, SyntaxChoice, Mouse, ReloadSyntax,
           SaveSettings, CloseMenu };
    Menu menu{{
        {"Tab width", "Spaces per expanded Tab and columns per tab stop. Sets the indent/unindent width."},
        {"Line numbers", "Show or hide the line-number gutter beside the document."},
        {"Auto-indent", "Copy leading whitespace when creating a new line."},
        {"Syntax highlighting", "Enable or disable syntax matching and color highlighting."},
        {"Tab key inserts", "Choose spaces or a literal tab character for the Tab key."},
        {"Hard wrap", "Split at a space or tab at or before the configured byte limit while typing. Does not affect bracketed paste."},
        {"Soft wrap", "Display long lines across rows without inserting line breaks. Hard wrap is independent."},
        {"Text width", "Byte limit for hard wrapping. Soft wrap uses the screen width."},
        {"Syntax", "Select a loaded syntax definition, or Auto for filename detection."},
        {"Mouse", "Enable or disable mouse reporting and pointer navigation."},
        {"Reload nanorc", "Reload syntax definitions from the application syntax directory."},
        {"Save settings", "Settings apply immediately. Write them now to ~/.config/fate/fate.conf; normal exit also saves."},
        {"Close", "Close this menu and return to the editor."},
    }};
    auto& feedback = menu.feedback;
    bool running = true;
    while (running) {
        menu.items[0].value = std::to_string(cfg.tab_width);
        menu.items[1].value = cfg.line_numbers ? "[on]" : "[off]";
        menu.items[2].value = cfg.auto_indent ? "[on]" : "[off]";
        menu.items[3].value = cfg.syntax_on ? "[on]" : "[off]";
        menu.items[4].value = cfg.expand_tab ? "[spaces]" : "[tab char]";
        menu.items[5].value = cfg.hard_wrap ? "[on]" : "[off]";
        menu.items[SoftWrap].value = cfg.soft_wrap ? "[on]" : "[off]";
        menu.items[TextWidth].value = std::to_string(cfg.text_width);
        menu.items[SyntaxChoice].value = cfg.syntax_name.empty() ? "[auto]"
            : "[" + cfg.syntax_name + "]";
        menu.items[Mouse].value = cfg.mouse ? "[on]" : "[off]";
        const int ch = menu.read_key(" FATE  /  Settings", " Arrows  Enter apply  Esc back");
        const int sel = menu.selected;
        if (ch == ERR || ch == 27 || ch == 'q' || ch == 3) running = false;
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
        else if (ch == '\n' || ch == '\r' || ch == KEY_ENTER) {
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
            case SaveSettings:
                feedback = save_config(cfg) ? "Settings saved to ~/.config/fate/fate.conf"
                                             : "Could not save settings. Check the account home and permissions.";
                break;
            case CloseMenu:
                running = false;
                break;
            }
        }
        if (!feedback.empty()) message = feedback;
    }
    apply_mouse(cfg);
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
    // Do not let queued input interrupt terminal updates before cursor placement.
    typeahead(-1);
    // Decode Alt shortcuts before treating a standalone Esc as Normal mode.
    define_key("\033c", KEY_F(2)); // Alt+C
    define_key("\033t", KEY_F(5)); // Alt+T
    define_key("\033[1;3C", KEY_F(3));
    define_key("\033[1;3D", KEY_F(4));
    register_editing_keys();
    curs_set(1);
    palette_init();
    bkgd(COLOR_PAIR(get_pair(FATE_TEXT, FATE_BASE)));

    std::vector<Buffer> buffers;
    std::string open_error;
    const auto open_initial = [&](const std::string& path) {
        Buffer b;
        if (b.load(path)) {
            buffers.push_back(std::move(b));
            return;
        }
        // An unreadable existing file must never become an empty named buffer.
        struct stat existing {};
        if (lstat(path.c_str(), &existing) != 0 && errno == ENOENT) {
            b.filename = path;
            buffers.push_back(std::move(b));
        } else {
            open_error = "Unable to open " + path;
        }
    };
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
                    open_initial(p);
                }
                globfree(&g);
                continue;
            }
            globfree(&g);
        }
        open_initial(arg);
    }
    if (buffers.empty()) buffers.push_back(Buffer());

    const bool bracketed_paste = enable_terminal_paste();
    Config cfg = load_config();
    apply_mouse(cfg);
    reload_nanorc(cfg);

    Mode mode = MODE_INSERT;
    std::string message = "Welcome to FATE  ·  ^S save  ·  ^X exit  ·  Alt+C config  ·  Alt+T tools";
    if (buffers.size() > 1)
        message = std::to_string(buffers.size()) + " files  ·  ^N next  ^P previous  ·  ^X closes one";
    if (!open_error.empty()) message = open_error;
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
        if (ch == PASTE_BEGIN) {
            const auto pasted = read_terminal_paste();
            if (confirm_discard) {
                confirm_discard = false;
                message = "Close cancelled; paste ignored";
            } else if (!pasted) message = "Incomplete or oversized paste rejected";
            else if (mode != MODE_INSERT || view.rows.empty())
                message = "Paste requires visible Insert mode";
            else {
                buf.insert_text(*pasted);
                message = "Pasted clipboard text";
            }
            continue;
        }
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
        if (ch == KEY_F(2)) { config_menu(cfg, message); continue; }
        if (ch == KEY_F(5)) { tools_menu(buf, cfg, message); continue; }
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
            if (buf.has_mark()) { buf.clear_mark(); message = "Mark cleared"; continue; }
            if (mode == MODE_INSERT) { mode = MODE_NORMAL; message = "-- NORMAL --"; }
            continue;
        }

        if (ch == 19) {                                        // ^S
            save_buffer(buf, message);
            continue;
        }

        if (view.rows.empty()) {
            message = "Resize terminal to edit";
            continue;
        }

        if (ch == FATE_CTRL_HOME) { buf.move_file_start(); continue; }
        if (ch == FATE_CTRL_END) { buf.move_file_end(); continue; }
        if (ch == FATE_MARK) { message = toggle_mark(buf); continue; }
        if (ch == FATE_COPY) { message = copy_text(buf); continue; }
        if (ch == FATE_INDENT || (ch == '\t' && buf.marked_region())) {
            message = run_tool(buf, cfg, TextTool::Indent);
            continue;
        }
        if (ch == FATE_UNINDENT) {
            message = run_tool(buf, cfg, TextTool::Unindent);
            continue;
        }
        if (ch == FATE_DELETE_REGION) {
            message = buf.delete_region() ? "Region deleted" : "No marked text";
            continue;
        }
        if (ch == 11) { message = cut_text(buf); continue; }          // ^K
        if (ch == 21) { message = buf.paste_clip() ? "Pasted" : "Clipboard empty"; continue; } // ^U
        // A marked region is never implicitly replaced or deleted by typing.

        if (mode == MODE_INSERT) {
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
            if (buf.has_mark()) {
                if (ch == KEY_UP) { view.move_vertical(buf, cfg, -1); continue; }
                if (ch == KEY_DOWN) { view.move_vertical(buf, cfg, 1); continue; }
                if (ch == KEY_LEFT) { buf.move_left(); continue; }
                if (ch == KEY_RIGHT) { buf.move_right(); continue; }
                if (ch == KEY_HOME) { buf.move_line_start(); continue; }
                if (ch == KEY_END) { buf.move_line_end(); continue; }
                if (ch == KEY_PPAGE) { view.move_vertical(buf, cfg, -edit_h); continue; }
                if (ch == KEY_NPAGE) { view.move_vertical(buf, cfg, edit_h); continue; }
            }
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
            case 'g': { int c2 = getch(); if (c2 == PASTE_BEGIN || c2 >= FATE_CTRL_HOME) ungetch(c2);
                        else if (c2 == 'g') buf.move_file_start(); } break;
            case 'x': buf.push_undo(); buf.delete_char();    break;
            case 'd': { int c2 = getch(); if (c2 == PASTE_BEGIN || c2 >= FATE_CTRL_HOME) ungetch(c2);
                        else if (c2 == 'd') {
                            message = cut_text(buf); } } break;
            case 'y': { int c2 = getch(); if (c2 == PASTE_BEGIN || c2 >= FATE_CTRL_HOME) ungetch(c2);
                        else if (c2 == 'y')
                            message = copy_text(buf); } break;
            case 'p': message = buf.paste_clip() ? "Pasted" : "Clipboard empty"; break;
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
                    else if (cmd == "config") config_menu(cfg, message);
                    else if (cmd == "tools") tools_menu(buf, cfg, message);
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
                    else if (cmd == "indent") message = run_tool(buf, cfg, TextTool::Indent);
                    else if (cmd == "unindent") message = run_tool(buf, cfg, TextTool::Unindent);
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

    if (bracketed_paste) disable_terminal_paste();
    endwin();
    if (!save_config(cfg))
        std::fputs("FATE: could not save settings to account home.\n", stderr);
    return 0;
}
