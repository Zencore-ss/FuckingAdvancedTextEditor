#include "pages.h"
#include "palette.h"
#include "paste.h"
#include <algorithm>
#include <ncurses.h>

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

static bool close_key(int ch) {
    return ch == 27 || ch == 'q' || ch == 3;
}

static void bar(int row, const char* text, int fg, int bg) {
    attrset(COLOR_PAIR(get_pair(fg, bg)) | A_BOLD);
    mvhline(row, 0, ' ', COLS);
    mvaddnstr(row, 0, text, COLS);
    attrset(A_NORMAL);
}

// Reserve the title and controls independently of the amount of wrapped text.
static bool draw_page(const char* title, const char* hints) {
    erase();
    if (COLS < 32 || LINES < 8) {
        mvaddnstr(0, 0, "Resize to 32x8 or Esc to close", COLS);
        return false;
    }
    bar(0, title, FATE_MAUVE, FATE_SURFACE);
    bar(LINES - 1, hints, FATE_PEACH, FATE_MANTLE);
    return true;
}

static int page_key() {
    refresh();
    int ch = getch();
    if (ch == PASTE_BEGIN) {
        read_terminal_paste();
        ch = KEY_RESIZE; // Discard paste without interpreting menu shortcuts.
    }
    return ch;
}

void show_help() {
    PageCursor cursor;
    static const std::vector<std::string> text = {
        "INSERT mode (default):",
        "  ^S              Save",
        "  ^X              Close buffer (^X again discards edits)",
        "  ^K              Cut marked text or current line",
        "  ^U              Paste region at cursor or line below",
        "  Alt+A           Start or clear marking (both modes)",
        "  Alt+6           Copy marked text or current line",
        "  Alt+Delete      Delete marked text (forward Del; no empty-region edit)",
        "  Empty mark      Copy/cut do nothing; clear mark for whole-line actions",
        "  Alt+I / Alt+U   Indent / unindent marked lines or current line",
        "  Tab             Indent marked lines; otherwise ordinary Tab",
        "  ^F              Find literal case-sensitive text in current buffer",
        "  ^G              This help (any mode)",
        "  Alt+C / F2      Settings (any mode)",
        "  Alt+T / F5      Buffer tools (any mode)",
        "  Alt+C > Soft wrap  Wrap the display without editing the file",
        "  Esc             Clear mark, otherwise enter NORMAL mode",
        "  Arrows          Move cursor",
        "  Home/End        Line start/end",
        "  PgUp/PgDn       Move by page",
        "  Backspace/Del   Delete one character or join lines",
        "  Ctrl+Home/End   File start/end (both modes)",
        "  Clipboard paste  Literal text in one undo step (bracketed paste)",
        "  Paste ignores auto-indent, tab expansion and hard wrap.",
        "",
        "NORMAL mode (after Esc):",
        "  i a A I o O     Enter INSERT mode",
        "  h j k l         Move cursor",
        "  With mark       Arrows, Home/End, PgUp/PgDn also move cursor",
        "  w b             Word forward / backward",
        "  0 $             Line start / end",
        "  gg G            File start / end",
        "  x               Delete character",
        "  dd              Cut marked text or current line",
        "  yy              Copy marked text or current line",
        "  p               Paste region or line",
        "  ^K ^U           Cut / paste (as in Insert mode)",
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
        "  :e [file]       Reload or replace current buffer with existing file",
        "  :e! [file]      Permit discard before reload or replacement",
        "  :syntax on|off  Toggle syntax highlighting",
        "  :syntax <name>  Force syntax (auto = detect again)",
        "  :entab          Convert indentation to tabs",
        "  :detab          Expand every tab to spaces",
        "  :trim           Remove trailing whitespace",
        "  :indent/:unindent  Indent/unindent marked lines or current line",
        "  :config         Settings menu",
        "  :tools          Tools: Enter then y to apply edits",
        "  Tools > Mark region  Start or clear the mark (no confirmation)",
        "  :help           This help",
        "",
        "Buffers (fate file1 file2 ...):",
        "  Alt+Right / ^N  Next buffer (also F3)",
        "  Alt+Left / ^P   Previous buffer (also F4)",
        "  :n  :prev       Same via the : prompt",
        "  ^X  :q          Close current buffer (quit on the last)",
        "",
        "q or Esc closes help. j/k or Up/Down scroll vertically.",
        "PgUp/PgDn move by page. Home/End jump to top/bottom.",
        "Ctrl-C closes Help, Settings, Tools, and cancels prompts.",
    };

    int top = 0;
    int last_width = 0;
    std::vector<std::string> rows;
    std::vector<int> source_lines;
    for (;;) {
        if (!draw_page(" FATE  /  Help", " j/k scroll  PgUp/Dn  q close")) {
            if (close_key(page_key())) return;
            continue;
        }
        const int width = COLS;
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
        const int visible_rows = LINES - 2;
        const int max_top = std::max(0, static_cast<int>(rows.size()) - visible_rows);
        top = std::min(top, max_top);

        for (int row = 0; row < visible_rows && top + row < static_cast<int>(rows.size()); ++row)
            mvaddnstr(1 + row, 0, rows[top + row].c_str(), width);

        const int ch = page_key();
        if (close_key(ch)) return;
        if (ch == KEY_UP || ch == 'k') { if (top > 0) --top; }
        else if (ch == KEY_DOWN || ch == 'j') { if (top < max_top) ++top; }
        else if (ch == KEY_PPAGE) top = std::max(0, top - visible_rows);
        else if (ch == KEY_NPAGE) top = std::min(max_top, top + visible_rows);
        else if (ch == KEY_HOME) top = 0;
        else if (ch == KEY_END) top = max_top;
    }
}

int Menu::read_key(const char* title, const char* hints, bool confirming) {
    const int count = static_cast<int>(items.size());
    for (;;) {
        if (!draw_page(title, hints)) {
            const int ch = page_key();
            if (close_key(ch)) return ERR;
            // Never accept a blind confirmation while the action is hidden.
            if (confirming && ch != KEY_RESIZE && ch != 'y' && ch != 'Y') return ch;
            continue;
        }

        const auto detail = wrap_text(feedback.empty() ? items[selected].description
                                                       : feedback, COLS);
        const int detail_rows = std::min(3, static_cast<int>(detail.size()));
        const int last_detail = static_cast<int>(detail.size()) - detail_rows;
        detail_top = std::min(detail_top, last_detail);
        // Leave three rows for details even when the selection changes.
        const int visible = std::min(count, LINES - 5);
        top = std::clamp(top, selected - visible + 1, selected);
        top = std::min(top, count - visible);

        for (int row = 0; row < visible; ++row) {
            const int i = top + row;
            const auto& item = items[i];
            const bool active = i == selected;
            const int pair = active ? get_pair(FATE_BASE, FATE_LAVENDER)
                                    : get_pair(FATE_TEXT, FATE_BASE);
            attrset(COLOR_PAIR(pair) | (active ? A_BOLD : 0));
            mvhline(1 + row, 0, ' ', COLS);
            mvaddstr(1 + row, 0, active ? "> " : "  ");
            mvaddnstr(1 + row, 2, item.label.c_str(), COLS - 2);
            if (!item.value.empty()) {
                const int start = 3 + static_cast<int>(item.label.size());
                const int x = std::max(start, COLS - 1 - static_cast<int>(item.value.size()));
                if (!active) attrset(COLOR_PAIR(get_pair(FATE_TEAL, FATE_BASE)));
                if (x < COLS) mvaddnstr(1 + row, x, item.value.c_str(), COLS - x);
            }
        }

        const int first = std::min(visible + 2, LINES - 4);
        attrset(COLOR_PAIR(get_pair(FATE_SUBTEXT, FATE_BASE)));
        for (int row = 0; row < detail_rows; ++row)
            mvaddnstr(first + row, 0, detail[detail_top + row].c_str(), COLS);
        attrset(A_NORMAL);
        if (!confirming && last_detail > 0)
            bar(LINES - 1, " PgUp/Dn details  Esc close", FATE_PEACH, FATE_MANTLE);

        const int ch = page_key();
        if (ch == KEY_RESIZE) continue;
        if (confirming) return ch;
        if (ch == KEY_UP || ch == KEY_DOWN) {
            selected = (selected + (ch == KEY_UP ? count - 1 : 1)) % count;
            detail_top = 0;
            feedback.clear();
        } else if (ch == KEY_PPAGE || ch == KEY_NPAGE) {
            detail_top = std::clamp(detail_top + (ch == KEY_PPAGE ? -1 : 1), 0, last_detail);
        } else {
            detail_top = 0;
            return ch;
        }
    }
}

std::optional<TextTool> choose_tool(std::string& message, bool marking) {
    PageCursor cursor;
    Menu menu{{
        {"Entab", "Convert indentation to tabs in the entire current buffer."},
        {"Detab", "Expand every tab to spaces in the entire current buffer."},
        {"Trim", "Remove trailing spaces and tabs from the entire current buffer."},
        {marking ? "Clear mark" : "Mark region",
         "Anchor a region at the cursor, then move to select text. Select again or press Esc to clear."},
        {"Indent", "Indent marked lines, or the current line, by one configured tab width. Alt+I."},
        {"Unindent", "Remove up to one tab width of leading whitespace from marked lines or the current line. Alt+U."},
    }};
    constexpr TextTool tools[] = {TextTool::Entab, TextTool::Detab, TextTool::Trim, TextTool::MarkRegion, TextTool::Indent, TextTool::Unindent};
    for (;;) {
        const int ch = menu.read_key(" FATE  /  Tools", " Arrows  Enter select  Esc back");
        if (ch == ERR || close_key(ch)) return std::nullopt;
        if (ch != '\n' && ch != KEY_ENTER && ch != '\r') continue;

        if (tools[menu.selected] == TextTool::MarkRegion) return TextTool::MarkRegion;
        menu.feedback.clear();
        const int answer = menu.read_key(" FATE  /  Tools", " Apply? y yes  other key cancel", true);
        if (answer == 'y' || answer == 'Y') return tools[menu.selected];
        message = menu.feedback = "Tool cancelled";
        if (answer == ERR) return std::nullopt;
    }
}
