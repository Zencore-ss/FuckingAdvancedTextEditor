#include "config.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <algorithm>

std::string default_nanorc_path() {
#ifdef NAVI_SYNTAX_DIR
    return std::string(NAVI_SYNTAX_DIR) + "/*.nanorc";
#else
    const char* prefix = getenv("PREFIX");
    if (prefix && std::strstr(prefix, "com.termux"))
        return std::string(prefix) + "/share/navi/syntax/*.nanorc";
    return "/usr/share/navi/syntax/*.nanorc";
#endif
}

Config load_config() {
    Config c;
    const char* prefix = getenv("PREFIX");
    if (prefix && std::strstr(prefix, "com.termux")) c.mouse = false;
    const char* home = getenv("HOME");
    if (!home) return c;

    std::ifstream f(std::string(home) + "/.config/navi/navi.conf");
    if (!f) return c;

    std::string line;
    while (std::getline(f, line)) {
        std::istringstream iss(line);
        std::string k;
        iss >> k;
        if      (k == "tab_width")    iss >> c.tab_width;
        else if (k == "line_numbers") { int v; if (iss >> v) c.line_numbers = v != 0; }
        else if (k == "auto_indent")  { int v; if (iss >> v) c.auto_indent = v != 0; }
        else if (k == "syntax_on")    { int v; if (iss >> v) c.syntax_on = v != 0; }
        else if (k == "expand_tab")   { int v; if (iss >> v) c.expand_tab = v != 0; }
        else if (k == "hard_wrap")    { int v; if (iss >> v) c.hard_wrap = v != 0; }
        else if (k == "text_width")   { int v; if (iss >> v) c.text_width = v; }
        else if (k == "syntax")       iss >> c.syntax_name;
        else if (k == "mouse")        { int v; if (iss >> v) c.mouse = v != 0; }
    }
    c.tab_width = std::max(1, std::min(16, c.tab_width));
    c.text_width = std::max(8, std::min(512, c.text_width));
    return c;
}

bool save_config(const Config& c) {
    const char* home = getenv("HOME");
    if (!home) return false;

    const std::string config_dir = std::string(home) + "/.config";
    const std::string dir = config_dir + "/navi";
    mkdir(config_dir.c_str(), 0755);
    mkdir(dir.c_str(), 0755);

    std::ofstream f(dir + "/navi.conf");
    if (!f) return false;

    f << "tab_width "    << c.tab_width    << "\n";
    f << "line_numbers " << c.line_numbers << "\n";
    f << "auto_indent "  << c.auto_indent  << "\n";
    f << "syntax_on "    << c.syntax_on    << "\n";
    f << "expand_tab "   << c.expand_tab   << "\n";
    f << "hard_wrap "    << c.hard_wrap    << "\n";
    f << "text_width "   << c.text_width   << "\n";
    f << "syntax "       << c.syntax_name  << "\n";
    f << "mouse "        << c.mouse        << "\n";
    f.flush();
    return static_cast<bool>(f);
}
