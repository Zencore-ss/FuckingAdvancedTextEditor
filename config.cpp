#include "config.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <glob.h>
#include <unistd.h>
#include <vector>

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

static bool has_readable_nanorc(const std::string& path) {
    if (path.empty()) return false;

    glob_t matches{};
    const int result = glob(path.c_str(), 0, nullptr, &matches);
    if (result != 0) {
        globfree(&matches);
        return false;
    }

    bool readable = false;
    for (size_t i = 0; i < matches.gl_pathc; ++i) {
        if (access(matches.gl_pathv[i], R_OK) == 0) {
            readable = true;
            break;
        }
    }
    globfree(&matches);
    return readable;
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
        else if (k == "expand_tab")   { int v; iss >> v; c.expand_tab   = v; }
        else if (k == "hard_wrap")    { int v; iss >> v; c.hard_wrap    = v; }
        else if (k == "text_width")   { iss >> c.text_width; }
        else if (k == "syntax")       { iss >> c.syntax_name; }
        else if (k == "mouse")        { int v; iss >> v; c.mouse        = v; }
        else if (k == "nanorc") {
            std::string v; std::getline(iss, v);
            size_t a = v.find_first_not_of(" \t");
            if (a != std::string::npos) c.nanorc_path = v.substr(a);
        }
    }
    const char* prefix = getenv("PREFIX");
    std::vector<std::string> candidates;
    if (!c.nanorc_path.empty()) candidates.push_back(c.nanorc_path);
    candidates.push_back(default_nanorc_path());
    if (prefix && *prefix)
        candidates.push_back(std::string(prefix) + "/share/navi/syntax/*.nanorc");
    candidates.push_back("/usr/share/navi/syntax/*.nanorc");

    for (const auto& candidate : candidates) {
        if (has_readable_nanorc(candidate)) {
            c.nanorc_path = candidate;
            return c;
        }
    }

    // Keep an explicitly configured path for an actionable reload diagnostic.
    if (c.nanorc_path.empty()) c.nanorc_path = default_nanorc_path();
    return c;
}

bool save_config(const Config& c) {
    const char* home = getenv("HOME");
    if (!home) return false;

    std::string config_dir = std::string(home) + "/.config";
    std::string dir = config_dir + "/navi";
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
    f << "nanorc "       << c.nanorc_path  << "\n";
    f.flush();
    return static_cast<bool>(f);
}
