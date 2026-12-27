#pragma once
#include "buffer.h"
#include "config.h"
#include "nanorc.h"
#include <vector>

enum Mode { MODE_INSERT, MODE_NORMAL };

struct EditorView {
    struct Row { int line, offset; };
    std::vector<Row> rows;
    int gutter, width;
    int cursor_x, cursor_y;

    void place_cursor(Buffer& buf, const Config& cfg, int y, int x) const;
    void move_vertical(Buffer& buf, const Config& cfg, int count) const;
};

EditorView render_draw(Buffer& buf, const Config& cfg,
                       const Syntax* syn, Mode mode,
                       const std::string& prompt, const std::string& message,
                       int buf_index = 0, int buf_count = 1);

void render_clear_style_cache();