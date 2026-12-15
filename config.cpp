#include "config.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>

std::string default_nanorc_path() {
    return "/usr/share/nano/*.nanorc";   // Termux: $PREFIX/share/nano/*.nanorc
}

static bool running_in_termux() {
    const char* prefix = getenv("PREFIX");
    return prefix && std::strstr(prefix, "com.termux") != nullptr;
}

Config load_config() {
    Config c;
    if (running_in_termux()) c.mouse = false;
    const char* home = getenv("HOME");
    if (!home) { c.nanorc_path = default_nanorc_path(); return c; }
    std::ifstream f(std::string(home) + "/.config/navi/navi.conf");
    if (!f) { c.nanorc_path = default_nanorc_path(); return c; }

    std::string line;
    while (std::getline(f, line)) {
        std::istringstream iss(line);
        std::string k; iss >> k;
        if      (k == "tab_width")    iss >> c.tab_width;
        else if (k == "line_numbers") { int v; iss >> v; c.line_numbers = v; }
        else if (k == "auto_indent")  { int v; iss >> v; c.auto_indent  = v; }
        else if (k == "syntax_on")    { int v; iss >> v; c.syntax_on    = v; }
        else if (k == "mouse")        { int v; iss >> v; c.mouse        = v; }
        else if (k == "nanorc") {
            std::string v; std::getline(iss, v);
            size_t a = v.find_first_not_of(" \t");
            if (a != std::string::npos) c.nanorc_path = v.substr(a);
        }
    }
    if (c.nanorc_path.empty()) c.nanorc_path = default_nanorc_path();
    return c;
}

void save_config(const Config& c) {
    const char* home = getenv("HOME");
    if (!home) return;
    std::string dir = std::string(home) + "/.config/navi";
    mkdir(dir.c_str(), 0755);
    std::ofstream f(dir + "/navi.conf");
    f << "tab_width "    << c.tab_width    << "\n";
    f << "line_numbers " << c.line_numbers << "\n";
    f << "auto_indent "  << c.auto_indent  << "\n";
    f << "syntax_on "    << c.syntax_on    << "\n";
    f << "mouse "        << c.mouse        << "\n";
    f << "nanorc "       << c.nanorc_path  << "\n";
}
