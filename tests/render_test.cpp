#include "palette.h"
#include "render.h"

#include <cstdio>
#include <iostream>
#include <string>

static std::string row_text(int row) {
    std::string text;
    for (int x = 0; x < COLS; ++x)
        text += static_cast<char>(mvinch(row, x) & A_CHARTEXT);
    return text;
}

static bool test_footer() {
    const Buffer buf;
    const Config cfg;
    for (int width : {32, 40, 71, 76, 80, 100}) {
        if (resizeterm(24, width) == ERR) return false;
        for (auto mode : {MODE_INSERT, MODE_NORMAL}) {
            render_draw(buf, cfg, nullptr, mode, "", "");
            const auto footer = row_text(LINES - 1);
            if (footer.find("^G Help") == std::string::npos ||
                footer.find("F2 Settings") == std::string::npos) return false;
            if (mode == MODE_NORMAL) {
                if (footer.find("i Insert") == std::string::npos ||
                    footer.find("^K") != std::string::npos ||
                    footer.find("Esc Normal") != std::string::npos) return false;
            } else if (footer.find("Esc Normal") == std::string::npos) return false;
            if (width >= 71 && footer.find(mode == MODE_INSERT ? "^U Paste" : "u Undo")
                               == std::string::npos) return false;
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

int main() {
    std::FILE* input = std::tmpfile();
    std::FILE* output = std::tmpfile();
    if (!input || !output) return 1;
    SCREEN* screen = newterm("xterm-256color", output, input);
    if (!screen) return 1;
    palette_init();
    const bool ok = test_footer();
    endwin();
    delscreen(screen);
    std::fclose(input);
    std::fclose(output);
    if (!ok) std::cerr << "FAIL: terminal rendering\n";
    return ok ? 0 : 1;
}
