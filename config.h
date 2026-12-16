#pragma once
#include <string>

struct Config {
    int  tab_width     = 4;
    bool line_numbers  = true;
    bool auto_indent   = true;
    bool syntax_on     = true;
    bool mouse         = true;
    std::string nanorc_path;
};

Config      load_config();
void        save_config(const Config& cfg);
std::string default_nanorc_path();
