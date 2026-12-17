#pragma once
#include <string>

struct Config {
    int  tab_width     = 4;
    bool line_numbers  = true;
    bool auto_indent   = true;
    bool syntax_on     = true;
    bool expand_tab    = true;
    bool hard_wrap     = false;
    int  text_width    = 80;
    std::string syntax_name;
    bool mouse         = true;
    std::string nanorc_path;
};

Config      load_config();
void        save_config(const Config& cfg);
std::string default_nanorc_path();
