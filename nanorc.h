#pragma once
#include <regex>
#include <string>
#include <vector>

struct ColorRule {
    int fg = -1, bg = -1;
    bool bold = false, italic = false;
    std::regex re;
};

struct Syntax {
    std::string name;
    std::regex file_re;
    bool has_file_re = false;
    std::regex header_re;
    bool has_header_re = false;
    std::vector<ColorRule> rules;
};

std::vector<Syntax> load_nanorc(const std::string& path);
const Syntax* pick_syntax(const std::vector<Syntax>& syns,
                          const std::string& filename,
                          const std::string& first_line = "");
