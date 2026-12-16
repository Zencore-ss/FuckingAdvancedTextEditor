#include "render.h"
#include "palette.h"
#include <ncurses.h>
#include <vector>

void render_draw(const Buffer& buf, const Config& cfg,
                 const Syntax* syn, Mode mode,
                 const std::string& prompt, const std::string& message,
                 int buf_index, int buf_count)
{
    int H, W;
    getmaxyx(stdscr, H, W);

    int default_pair = get_pair(NAVI_TEXT, NAVI_BASE);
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
                int nump = get_pair(NAVI_SUBTEXT, NAVI_BASE);
                attron(COLOR_PAIR(nump));
                mvaddstr(row, 0, num);
                attroff(COLOR_PAIR(nump));
                int sepp = get_pair(NAVI_OVERLAY, NAVI_BASE);
                attron(COLOR_PAIR(sepp));
                mvaddch(row, 5, ACS_VLINE);
                attroff(COLOR_PAIR(sepp));
            }
        }
        if (line_i >= buf.num_lines()) continue;

        const std::string& l = buf.lines[line_i];

        // build per-column attributes
        std::vector<int>   pairs(l.size(), default_pair);
        std::vector<attr_t> attrs(l.size(), A_NORMAL);

        if (syn && cfg.syntax_on && !l.empty()) {
            for (const auto& r : syn->rules) {
                auto begin = std::sregex_iterator(l.begin(), l.end(), r.re);
                auto end   = std::sregex_iterator();
                for (auto it = begin; it != end; ++it) {
                    size_t s = it->position();
                    size_t e = s + it->length();
                    int fg = r.fg >= 0 ? r.fg : NAVI_TEXT;
                    int bg = r.bg >= 0 ? r.bg : NAVI_BASE;
                    int p  = get_pair(fg, bg);
                    for (size_t i = s; i < e && i < l.size(); ++i) {
                        pairs[i] = p;
                        if (r.bold)   attrs[i] |= A_BOLD;
                        if (r.italic) attrs[i] |= A_ITALIC;
                    }
                }
            }
        }

        int text_w = W - gutter;
        int col = 0;
        size_t start = 0;
        while (start < l.size() && col < buf.left + text_w) {
            size_t e = start + 1;
            while (e < l.size() && pairs[e] == pairs[start]
                                && attrs[e] == attrs[start]) e++;
            attron(COLOR_PAIR(pairs[start]));
            attron(attrs[start]);
            for (size_t i = start; i < e && col < buf.left + text_w; ++i) {
                unsigned char c = (unsigned char)l[i];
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
            attroff(attrs[start]);
            attroff(COLOR_PAIR(pairs[start]));
            start = e;
        }
    }

    // ── Status bar ─────────────────────────────────────────────
    int status_y = H - 3;
    int status_pair = get_pair(NAVI_BASE, NAVI_SURFACE);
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
        int p = get_pair(NAVI_PEACH, NAVI_BASE);
        attron(COLOR_PAIR(p));
        mvhline(msg_y, 0, ' ', W);
        mvaddnstr(msg_y, 0, prompt.c_str(), W);
        attroff(COLOR_PAIR(p));
    } else if (!message.empty()) {
        int p = get_pair(NAVI_YELLOW, NAVI_BASE);
        attron(COLOR_PAIR(p));
        mvhline(msg_y, 0, ' ', W);
        mvaddnstr(msg_y, 0, message.c_str(), W);
        attroff(COLOR_PAIR(p));
    }

    // ── Help footer ────────────────────────────────────────────
    int help_y = H - 1;
    int help_pair = get_pair(NAVI_SUBTEXT, NAVI_MANTLE);
    attron(COLOR_PAIR(help_pair));
    mvhline(help_y, 0, ' ', W);
    const char* help = (W >= 76)
        ? " ^S Save   ^X Exit   ^K Cut   ^U Paste   ^F Find   Esc+C Config  Esc Normal "
        : (W >= 68)
        ? " ^S Save  ^X Exit  ^K Cut  ^U Paste  ^F Find  Esc+C Cfg  Esc Normal "
        : " ^S Save  ^X Exit  Esc+C Cfg  Esc Normal ";
    mvaddnstr(help_y, 0, help, W);
    attroff(COLOR_PAIR(help_pair));

    // cursor
    int vy = buf.cy - buf.top;
    int vx = buf.cx - buf.left + gutter;
    if (vy >= 0 && vy < edit_h && vx >= 0 && vx < W)
        move(vy, vx);

    refresh();
}
