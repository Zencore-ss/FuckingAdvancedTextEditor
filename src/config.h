#pragma once
#include <string>

struct Config {
    int  tab_width     = 4;
    bool line_numbers  = true;
    bool auto_indent   = true;
    bool syntax_on     = true;
    bool expand_tab    = true;
    bool soft_wrap     = false;
    bool hard_wrap     = false;
    int  text_width    = 80;
    std::string syntax_name;
    bool mouse         = true;
};

Config      load_config();
bool        save_config(const Config& cfg);
std::string config_home_directory();
Config      load_config_from_home(const std::string& home, bool default_mouse = true);
bool        save_config_to_home(const Config& cfg, const std::string& home);
std::string default_nanorc_path();
