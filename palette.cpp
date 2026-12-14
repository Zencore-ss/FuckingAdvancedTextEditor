#include "palette.h"
#include <map>
#include <utility>

#ifndef A_ITALIC
#define A_ITALIC 0
#endif

static std::map<std::pair<int,int>, int> pair_cache;
static int next_pair = 1;

static void set_color(short idx, int r, int g, int b) {
    if (can_change_color())
        init_color(idx, r*1000/255, g*1000/255, b*1000/255);
}

void palette_init() {
    start_color();
    use_default_colors();

    // Catppuccin Mocha (cohesive pastel jewel-tone palette)
    set_color(NAVI_BASE,     0x1e, 0x1e, 0x2e);
    set_color(NAVI_TEXT,     0xcd, 0xd6, 0xf4);
    set_color(NAVI_LAVENDER, 0xb4, 0xbe, 0xfe);
    set_color(NAVI_BLUE,     0x89, 0xb4, 0xfa);
    set_color(NAVI_TEAL,     0x94, 0xe2, 0xd5);
    set_color(NAVI_GREEN,    0xa6, 0xe3, 0xa1);
    set_color(NAVI_YELLOW,   0xf9, 0xe2, 0xaf);
    set_color(NAVI_PEACH,    0xfa, 0xb3, 0x87);
    set_color(NAVI_RED,      0xf3, 0x8b, 0xa8);
    set_color(NAVI_MAUVE,    0xcb, 0xa6, 0xf7);
    set_color(NAVI_PINK,     0xf5, 0xc2, 0xe7);
    set_color(NAVI_SUBTEXT,  0xa6, 0xad, 0xc8);
    set_color(NAVI_SURFACE,  0x31, 0x32, 0x44);
    set_color(NAVI_OVERLAY,  0x45, 0x47, 0x5a);
    set_color(NAVI_MANTLE,   0x18, 0x18, 0x25);
}

int color_from_name(const std::string& name, bool& bright) {
    std::string n = name;
    bright = false;
    if (n.size() > 6 && n.compare(0, 6, "bright") == 0) {
        n = n.substr(6);
        bright = true;
    }
    if (n == "black")   return NAVI_BASE;
    if (n == "red")     return NAVI_RED;
    if (n == "green")   return NAVI_GREEN;
    if (n == "yellow")  return NAVI_YELLOW;
    if (n == "blue")    return NAVI_BLUE;
    if (n == "magenta") return NAVI_MAUVE;
    if (n == "cyan")    return NAVI_TEAL;
    if (n == "white")   return NAVI_TEXT;
    if (n == "normal")  return -1;
    return NAVI_TEXT;
}

int get_pair(int fg, int bg) {
    auto key = std::make_pair(fg, bg);
    auto it = pair_cache.find(key);
    if (it != pair_cache.end()) return it->second;
    if (next_pair >= COLOR_PAIRS) return 0;
    int p = next_pair++;
    init_pair(p, fg, bg);
    pair_cache[key] = p;
    return p;
}
