#include "render.h"
#include "text_cells.h"
#include <cwchar>
#include <wchar.h>
#include "palette.h"
#include <ncurses.h>
#include <algorithm>
#include <unordered_map>
#include <vector>

namespace {

struct LineStyle {
    std::vector<int>   pairs;
    std::vector<attr_t> attrs;
};

std::unordered_map<std::string, LineStyle> g_style_cache;
const Syntax* g_style_syn = nullptr;
bool g_style_syntax_on = false;

const LineStyle& style_for(const std::string& l, const Syntax* syn,
                           bool syntax_on, int default_pair)
{
    auto it = g_style_cache.find(l);
    if (it != g_style_cache.end()) return it->second;

    LineStyle st;
    st.pairs.assign(l.size(), default_pair);
    st.attrs.assign(l.size(), A_NORMAL);

    if (syn && syntax_on && !l.empty()) {
        for (const auto& r : syn->rules) {
            auto begin = std::sregex_iterator(l.begin(), l.end(), r.re);
            auto end   = std::sregex_iterator();
            for (auto it2 = begin; it2 != end; ++it2) {
                size_t s = it2->position();
                size_t e = s + it2->length();
                int fg = r.fg >= 0 ? r.fg : FATE_TEXT;
                int bg = r.bg >= 0 ? r.bg : FATE_BASE;
                int p  = get_pair(fg, bg);
                for (size_t i = s; i < e && i < l.size(); ++i) {
                    st.pairs[i] = p;
                    if (r.bold)   st.attrs[i] |= A_BOLD;
                    if (r.italic) st.attrs[i] |= A_ITALIC;
                }
            }
        }
    }

    if (g_style_cache.size() >= 8192) g_style_cache.clear();
    auto ins = g_style_cache.emplace(l, std::move(st));
    return ins.first->second;
}

std::string shortcut_footer(Mode mode, int width, bool marking) {
    std::string text;
    const std::string gap = width >= 88 ? "  " : " ";
    const auto add = [&](const std::string& shortcut) {
        const std::string item = text.empty() ? shortcut : gap + shortcut;
        if (text.size() + item.size() <= static_cast<size_t>(width))
            text += item;
    };
    add("^G Help");
    if (marking) {
        add("Alt+A Clear");
        add("Alt+6 Copy");
        add("^K Cut");
        add("Alt+Del Delete");
        add("Alt+I Indent");
        add("Alt+U Unindent");
        add("^U Paste");
        return text;
    }
    add(mode == MODE_INSERT ? "Esc Normal" : "i Insert");
    add("Alt+C Config");
    add("Alt+T Tools");
    if (mode == MODE_NORMAL) add(": Command");
    add("^S Save");
    add("^X Close");
    add("^F Find");
    if (mode == MODE_INSERT) add("^K Cut" + gap + "^U Paste");
    else add("u Undo");
    add("Alt+A Mark");
    return text;
}

// Use the same byte-to-cell mapping for drawing, scrolling and editing.
struct Glyph {
    std::size_t bytes;
    int cells;
    wchar_t character;
    bool tab;
};

Glyph glyph_at(const std::string& text, std::size_t pos, int col, int tab_width) {
    const auto c = static_cast<unsigned char>(text[pos]);
    if (c == '\t') return {1, tab_width - col % tab_width, L' ', true};
    const auto bytes = text_unit_size(text, pos);
    if (c >= 32 && c < 127) return {1, 1, static_cast<wchar_t>(c), false};
    if (bytes > 1) {
        std::mbstate_t state{};
        wchar_t character = 0;
        if (std::mbrtowc(&character, text.data() + pos, bytes, &state) == bytes) {
            const int cells = wcwidth(character);
            if (cells > 0) return {bytes, cells, character, false};
        }
    }
    // Invalid bytes or unsupported zero-width glyphs visibly occupy one cell.
    return {bytes, 1, L'?', false};
}

int display_column(const std::string& text, size_t bytes, int tab_width) {
    int col = 0;
    for (size_t i = 0; i < std::min(bytes, text.size());) {
        const auto glyph = glyph_at(text, i, col, tab_width);
        if (i + glyph.bytes > bytes) break;
        col += glyph.cells;
        i += glyph.bytes;
    }
    return col;
}

int byte_at_column(const std::string& text, int offset, int x, int tab_width,
                   int width, bool moving_up = false) {
    int col = 0;
    for (size_t i = 0; i < text.size();) {
        const auto glyph = glyph_at(text, i, col, tab_width);
        const int next = col + glyph.cells;
        if (next > offset + x) {
            const bool after = col < offset && !(moving_up && next >= offset + width);
            return static_cast<int>(i + (after ? glyph.bytes : 0));
        }
        col = next;
        i += glyph.bytes;
    }
    return static_cast<int>(text.size());
}

int last_offset(const Buffer& buf, int line, int width, int tab_width) {
    const auto& text = buf.lines[line];
    int cells = display_column(text, text.size(), tab_width);
    // A selected line separator needs a visible cell, just like an EOF cursor.
    const auto region = buf.marked_region();
    const bool selected_separator = region && line + 1 < buf.num_lines() &&
        region->contains({line, static_cast<int>(text.size())});
    if (!selected_separator && (line != buf.cy || buf.cx != static_cast<int>(text.size())))
        cells = std::max(0, cells - 1);
    return cells / width * width;
}

EditorView layout(Buffer& buf, const Config& cfg, int height, int columns) {
    EditorView view{};
    view.gutter = cfg.line_numbers && columns > 6 ? 6 : 0;
    view.width = std::max(1, columns - view.gutter);
    if (height < 1) return view;
    buf.cx = static_cast<int>(text_boundary(buf.line(), buf.cx));

    if (!cfg.soft_wrap) {
        buf.wrap_offset = 0;
        buf.top = std::clamp(buf.top, buf.cy - height + 1, buf.cy);
        const int col = display_column(buf.line(), buf.cx, cfg.tab_width);
        buf.left = std::clamp(buf.left, std::max(0, col - view.width + 1), col);
        // Reveal the start again when resizing or switching to a short line.
        if (buf.left && display_column(buf.line(), buf.line().size(), cfg.tab_width) < view.width)
            buf.left = 0;
        view.cursor_y = buf.cy - buf.top;
        view.cursor_x = view.gutter + col - buf.left;
        for (int y = 0; y < height && buf.top + y < buf.num_lines(); ++y)
            view.rows.push_back({buf.top + y, buf.left});
        return view;
    }

    const int width = view.width;
    const int col = display_column(buf.line(), buf.cx, cfg.tab_width);
    view.cursor_x = view.gutter + col % width;
    // Walk back at most one screen from the cursor. File jumps never need
    // a wrapping pass over the entire document.
    int first = buf.cy;
    int offset = col / width * width;
    while (view.cursor_y < height - 1 &&
           (first > buf.top || (first == buf.top && offset > buf.wrap_offset))) {
        if (offset > 0) offset -= width;
        else {
            --first;
            offset = last_offset(buf, first, width, cfg.tab_width);
        }
        ++view.cursor_y;
    }
    buf.top = first;
    buf.wrap_offset = offset;
    buf.left = 0;
    for (int line = first; line < buf.num_lines(); ++line) {
        const int last = last_offset(buf, line, width, cfg.tab_width);
        for (int start = line == first ? offset : 0; start <= last; start += width) {
            view.rows.push_back({line, start});
            if (static_cast<int>(view.rows.size()) == height) return view;
        }
    }
    return view;
}

} // namespace

void EditorView::place_cursor(Buffer& buf, const Config& cfg, int y, int x) const {
    if (y < 0 || y >= static_cast<int>(rows.size())) return;
    const auto& row = rows[y];
    buf.cy = row.line;
    buf.cx = byte_at_column(buf.line(), row.offset, std::max(0, x - gutter),
                            cfg.tab_width, width);
}

void EditorView::move_vertical(Buffer& buf, const Config& cfg, int count) const {
    if (!cfg.soft_wrap) {
        const int col = display_column(buf.line(), buf.cx, cfg.tab_width);
        buf.cy = std::clamp(buf.cy + count, 0, buf.num_lines() - 1);
        buf.cx = byte_at_column(buf.line(), 0, col, cfg.tab_width, width);
        return;
    }
    if (rows.empty()) return;
    const bool moving_up = count < 0;
    Row to = rows[cursor_y];
    while (count < 0) {
        const int steps = std::min(-count, to.offset / width);
        to.offset -= steps * width;
        count += steps;
        if (!count || !to.line) break;
        --to.line;
        to.offset = last_offset(buf, to.line, width, cfg.tab_width);
        ++count;
    }
    while (count > 0) {
        const int last = last_offset(buf, to.line, width, cfg.tab_width);
        const int steps = std::min(count, (last - to.offset) / width);
        to.offset += steps * width;
        count -= steps;
        if (!count || to.line + 1 == buf.num_lines()) break;
        ++to.line;
        to.offset = 0;
        --count;
    }
    buf.cy = to.line;
    buf.cx = byte_at_column(buf.line(), to.offset, cursor_x - gutter, cfg.tab_width,
                            width, moving_up);
}

void render_clear_style_cache()
{
    g_style_cache.clear();
    g_style_syn = nullptr;
}

EditorView render_draw(Buffer& buf, const Config& cfg,
                       const Syntax* syn, Mode mode,
                       const std::string& prompt, const std::string& message,
                       int buf_index, int buf_count)
{
    int H, W;
    getmaxyx(stdscr, H, W);

    int default_pair = get_pair(FATE_TEXT, FATE_BASE);
    bkgd(COLOR_PAIR(default_pair));
    erase();

    const int edit_h = H - 3;
    EditorView view = layout(buf, cfg, edit_h, W);
    if (edit_h < 1) {
        if (H > 0) mvaddnstr(0, 0, "Resize terminal to edit", W);
        refresh();
        return view;
    }
    if (syn != g_style_syn || cfg.syntax_on != g_style_syntax_on) {
        g_style_cache.clear();
        g_style_syn = syn;
        g_style_syntax_on = cfg.syntax_on;
    }

    // Carry the byte and column across continuation rows. Syntax matching
    // still sees the complete source line, even when its beginning is hidden.
    int col = 0;
    size_t byte = 0;
    const LineStyle* style = nullptr;
    const auto region = buf.marked_region();
    for (int y = 0; y < static_cast<int>(view.rows.size()); ++y) {
        const auto& row = view.rows[y];
        const auto& text = buf.lines[row.line];
        if (!y || row.line != view.rows[y - 1].line) {
            col = 0;
            byte = 0;
            style = &style_for(text, syn, cfg.syntax_on, default_pair);
        }
        if (view.gutter) {
            if (!cfg.soft_wrap || row.offset == 0) {
                char num[16];
                snprintf(num, sizeof(num), "%4d ", row.line + 1);
                const int nump = get_pair(FATE_SUBTEXT, FATE_BASE);
                attron(COLOR_PAIR(nump));
                mvaddnstr(y, 0, num, view.gutter - 1);
                attroff(COLOR_PAIR(nump));
            }
            mvaddch(y, view.gutter - 1, ACS_VLINE | COLOR_PAIR(get_pair(FATE_OVERLAY, FATE_BASE)));
        }

        const int end = row.offset + view.width;
        while (byte < text.size() && col < end) {
            const auto glyph = glyph_at(text, byte, col, cfg.tab_width);
            const int next = col + glyph.cells;
            const int start = std::max(col, row.offset);
            const int stop = std::min(next, end);
            const int pair = style->pairs[byte];
            const bool marked = region && region->contains({row.line, static_cast<int>(byte)});
            const attr_t attrs = style->attrs[byte] | (marked ? A_REVERSE : 0);
            if (!glyph.tab && start == col && stop == next && glyph.cells == 1 &&
                glyph.character < 127) {
                mvaddch(y, view.gutter + col - row.offset,
                        static_cast<chtype>(glyph.character) | COLOR_PAIR(pair) | attrs);
            } else if (!glyph.tab && start == col && stop == next) {
                const wchar_t chars[] = {glyph.character, L'\0'};
                cchar_t cell{};
                if (setcchar(&cell, chars, attrs, static_cast<short>(pair), nullptr) == OK)
                    mvadd_wch(y, view.gutter + col - row.offset, &cell);
            } else {
                // Tabs may span rows; a clipped wide glyph uses placeholders.
                for (int x = start; x < stop; ++x)
                    mvaddch(y, view.gutter + x - row.offset,
                            (glyph.tab ? ' ' : '?') | COLOR_PAIR(pair) | attrs);
            }
            if (next > end) break;
            col = next;
            byte += glyph.bytes;
        }
        // Highlight the selected newline in a vacant cell, including empty lines.
        if (region && byte == text.size() && row.line + 1 < buf.num_lines() &&
            col >= row.offset && col < end &&
            region->contains({row.line, static_cast<int>(byte)}))
            mvaddch(y, view.gutter + col - row.offset, ' ' | COLOR_PAIR(default_pair) | A_REVERSE);
    }

    // ── Status bar ─────────────────────────────────────────────
    int status_y = H - 3;
    const int status_pair = can_change_color() && COLORS > FATE_SURFACE
        ? get_pair(FATE_TEXT, FATE_SURFACE)
        : get_pair(COLOR_WHITE, COLOR_BLACK);
    attron(COLOR_PAIR(status_pair) | A_BOLD);
    mvhline(status_y, 0, ' ', W);
    const char* mode_name = (mode == MODE_INSERT) ? "INSERT" : "NORMAL";
    std::string status = std::string("  ") + mode_name + (buf.has_mark() ? " MARK " : "   ") +
        (buf.filename.empty() ? "[No Name]" : buf.filename.c_str()) +
        (buf.modified ? " ●" : "");
    if (syn) status += " [" + syn->name + "]";
    if (buf_count > 1)
        status += " [" + std::to_string(buf_index + 1) + "/" +
                  std::to_string(buf_count) + "]";
    status += "   L" + std::to_string(buf.cy + 1) + ":C" + std::to_string(buf.cx + 1);
    mvaddnstr(status_y, 0, status.c_str(), W);
    attroff(COLOR_PAIR(status_pair) | A_BOLD);

    // ── Message / prompt line ─────────────────────────────────
    int msg_y = H - 2;
    if (!prompt.empty()) {
        int p = get_pair(FATE_PEACH, FATE_BASE);
        attron(COLOR_PAIR(p));
        mvhline(msg_y, 0, ' ', W);
        mvaddnstr(msg_y, 0, prompt.c_str(), W);
        attroff(COLOR_PAIR(p));
    } else if (!message.empty()) {
        int p = get_pair(FATE_YELLOW, FATE_BASE);
        attron(COLOR_PAIR(p));
        mvhline(msg_y, 0, ' ', W);
        mvaddnstr(msg_y, 0, message.c_str(), W);
        attroff(COLOR_PAIR(p));
    }

    // ── Help footer ────────────────────────────────────────────
    int help_y = H - 1;
    int help_pair = get_pair(FATE_TEXT, FATE_MANTLE);
    attron(COLOR_PAIR(help_pair));
    mvhline(help_y, 0, ' ', W);
    const std::string help = shortcut_footer(mode, W, buf.has_mark());
    mvaddnstr(help_y, 0, help.c_str(), W);
    attroff(COLOR_PAIR(help_pair));

    if (!view.rows.empty()) move(view.cursor_y, view.cursor_x);
    refresh();
    return view;
}
