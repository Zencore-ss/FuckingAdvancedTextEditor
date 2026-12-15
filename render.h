#pragma once
#include "buffer.h"
#include "config.h"
#include "nanorc.h"

enum Mode { MODE_INSERT, MODE_NORMAL };

void render_draw(const Buffer& buf, const Config& cfg,
                 const Syntax* syn, Mode mode,
                 const std::string& prompt, const std::string& message);

void render_clear_style_cache();
