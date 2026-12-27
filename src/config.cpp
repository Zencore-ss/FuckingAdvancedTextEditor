#include "config.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <algorithm>
#include <pwd.h>
#include <unistd.h>
#include <vector>
#include <cerrno>

std::string config_home_directory() {
    long suggested = sysconf(_SC_GETPW_R_SIZE_MAX);
    size_t size = suggested > 0 ? static_cast<size_t>(suggested) : 16384;
    constexpr size_t max_size = 1024 * 1024;

    while (size <= max_size) {
        std::vector<char> buffer(size);
        struct passwd entry {};
        struct passwd* result = nullptr;
        const int status = getpwuid_r(getuid(), &entry, buffer.data(),
                                      buffer.size(), &result);
        if (status == ERANGE) {
            size *= 2;
            continue;
        }
        if (status != 0 || !result || !entry.pw_dir ||
            entry.pw_dir[0] != '/') {
            return {};
        }
        return entry.pw_dir;
    }
    return {};
}

std::string default_nanorc_path() {
#ifdef FATE_SYNTAX_DIR
    return std::string(FATE_SYNTAX_DIR) + "/*.nanorc";
#else
    const char* prefix = getenv("PREFIX");
    if (prefix && std::strstr(prefix, "com.termux"))
        return std::string(prefix) + "/share/fate/syntax/*.nanorc";
    return "/usr/share/fate/syntax/*.nanorc";
#endif
}

Config load_config_from_home(const std::string& home, bool default_mouse) {
    Config c;
    c.mouse = default_mouse;
    if (home.empty() || home[0] != '/') return c;

    std::ifstream f(home + "/.config/fate/fate.conf");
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
        else if (k == "soft_wrap")    { int v; if (iss >> v) c.soft_wrap = v != 0; }
        else if (k == "hard_wrap")    { int v; if (iss >> v) c.hard_wrap = v != 0; }
        else if (k == "text_width")   { int v; if (iss >> v) c.text_width = v; }
        else if (k == "syntax")       iss >> c.syntax_name;
        else if (k == "mouse")        { int v; if (iss >> v) c.mouse = v != 0; }
    }
    c.tab_width = std::max(1, std::min(16, c.tab_width));
    c.text_width = std::max(8, std::min(512, c.text_width));
    return c;
}

Config load_config() {
    const char* prefix = getenv("PREFIX");
    const bool termux = prefix && std::strstr(prefix, "com.termux");
    const std::string home = config_home_directory();
    if (home.empty()) {
        Config defaults;
        defaults.mouse = !termux;
        return defaults;
    }
    return load_config_from_home(home, !termux);
}

bool save_config_to_home(const Config& c, const std::string& home) {
    if (home.empty() || home[0] != '/') return false;

    const std::string config_dir = home + "/.config";
    const std::string dir = config_dir + "/fate";
    mkdir(config_dir.c_str(), 0755);
    mkdir(dir.c_str(), 0755);

    std::ofstream f(dir + "/fate.conf");
    if (!f) return false;

    f << "tab_width "    << c.tab_width    << "\n";
    f << "line_numbers " << c.line_numbers << "\n";
    f << "auto_indent "  << c.auto_indent  << "\n";
    f << "syntax_on "    << c.syntax_on    << "\n";
    f << "expand_tab "   << c.expand_tab   << "\n";
    f << "soft_wrap "     << c.soft_wrap     << "\n";
    f << "hard_wrap "    << c.hard_wrap    << "\n";
    f << "text_width "   << c.text_width   << "\n";
    f << "syntax "       << c.syntax_name  << "\n";
    f << "mouse "        << c.mouse        << "\n";
    f.close(); // Report delayed write failures as well.
    return static_cast<bool>(f);
}

bool save_config(const Config& c) {
    return save_config_to_home(c, config_home_directory());
}
