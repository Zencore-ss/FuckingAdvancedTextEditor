#include "render.h"
#include "palette.h"
#include <ncurses.h>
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

std::string shortcut_footer(Mode mode, int width) {
    std::string text;
    const std::string gap = width >= 78 ? "  " : " ";
    const auto add = [&](const std::string& shortcut) {
        const std::string item = text.empty() ? shortcut : gap + shortcut;
        if (text.size() + item.size() <= static_cast<size_t>(width))
            text += item;
    };
    add("^G Help");
    add(mode == MODE_INSERT ? "Esc Normal" : "i Insert");
    add("F2 Settings");
    if (mode == MODE_NORMAL) add(": Command");
    add("^S Save");
    add("^X Close");
    add("^F Find");
    if (mode == MODE_INSERT) add("^K Cut" + gap + "^U Paste");
    else add("u Undo");
    return text;
}

} // namespace

void render_clear_style_cache()
{
    g_style_cache.clear();
    g_style_syn = nullptr;
}

void render_draw(const Buffer& buf, const Config& cfg,
                 const Syntax* syn, Mode mode,
                 const std::string& prompt, const std::string& message,
                 int buf_index, int buf_count)
{
    int H, W;
    getmaxyx(stdscr, H, W);

    int default_pair = get_pair(FATE_TEXT, FATE_BASE);
    bkgd(COLOR_PAIR(default_pair));
    erase();

    int gutter  = cfg.line_numbers ? 6 : 0;
    int edit_h  = H - 3;

    for (int row = 0; row < edit_h; ++row) {
        int line_i = buf.top + row;

        if (cfg.line_numbers) {
            if (line_i < buf.num_lines()) {
                char num[16];
                snprintf(num, sizeof(num), "%4d ", line_i + 1);
                int nump = get_pair(FATE_SUBTEXT, FATE_BASE);
                attron(COLOR_PAIR(nump));
                mvaddstr(row, 0, num);
                attroff(COLOR_PAIR(nump));
                int sepp = get_pair(FATE_OVERLAY, FATE_BASE);
                attron(COLOR_PAIR(sepp));
                mvaddch(row, 5, ACS_VLINE);
                attroff(COLOR_PAIR(sepp));
            }
        }
        if (line_i >= buf.num_lines()) continue;

        const std::string& l = buf.lines[line_i];

        if (syn != g_style_syn || cfg.syntax_on != g_style_syntax_on) {
            g_style_cache.clear();
            g_style_syn = syn;
            g_style_syntax_on = cfg.syntax_on;
        }

        int text_w = W - gutter;
        int col = 0;
        const LineStyle& st = style_for(l, syn, cfg.syntax_on, default_pair);

        size_t start = 0;
        while (start < l.size() && col < buf.left + text_w) {
            size_t e = start + 1;
            while (e < l.size() && st.pairs[e] == st.pairs[start]
                                && st.attrs[e] == st.attrs[start]) e++;
            attron(COLOR_PAIR(st.pairs[start]));
            attron(st.attrs[start]);
            for (size_t i = start; i < e && col < buf.left + text_w; ++i) {               unsigned char c = (unsigned char)l[i];
                if (c == '\t') {
                    int tw = cfg.tab_width - (col % cfg.tab_width);
                    for (int k = 0; k < tw && col < buf.left + text_w; ++k, ++col)
                        if (col >= buf.left)
                            mvaddch(row, gutter + col - buf.left, ' ');
                } else if (c < 32) {
                    if (col >= buf.left)
                        mvaddch(row, gutter + col - buf.left, '?');
                    col++;
                } else if ((c & 0xC0) != 0x80) {   // skip UTF-8 continuation
                    if (col >= buf.left)
                        mvaddch(row, gutter + col - buf.left, c);
                    col++;
                }
            }
            attroff(st.attrs[start]);
            attroff(COLOR_PAIR(st.pairs[start]));
            start = e;
        }
    }

    // ── Status bar ─────────────────────────────────────────────
    int status_y = H - 3;
    const int status_pair = can_change_color() && COLORS > FATE_SURFACE
        ? get_pair(FATE_TEXT, FATE_SURFACE)
        : get_pair(COLOR_WHITE, COLOR_BLACK);
    attron(COLOR_PAIR(status_pair) | A_BOLD);
    mvhline(status_y, 0, ' ', W);
    const char* mode_name = (mode == MODE_INSERT) ? "INSERT" : "NORMAL";
    std::string status = std::string("  ") + mode_name + "   " +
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
    const std::string help = shortcut_footer(mode, W);
    mvaddnstr(help_y, 0, help.c_str(), W);
    attroff(COLOR_PAIR(help_pair));

    // cursor
    int vy = buf.cy - buf.top;
    int vx = buf.cx - buf.left + gutter;
    if (vy >= 0 && vy < edit_h && vx >= 0 && vx < W)
        move(vy, vx);

    refresh();
}
