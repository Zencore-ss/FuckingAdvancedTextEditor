#include "nanorc.h"
#include "palette.h"
#include <fstream>
#include <sstream>
#include <iomanip>

static std::string translate_nano_boundaries(const std::string& pattern) {
    std::string translated;
    translated.reserve(pattern.size());

    for (size_t i = 0; i < pattern.size(); ++i) {
        if (pattern[i] == '\\' && i + 1 < pattern.size()) {
            if (pattern[i + 1] == '<') {
                translated += "(^|[^[:alnum:]_])";
                ++i;
                continue;
            }
            if (pattern[i + 1] == '>') {
                translated += "($|[^[:alnum:]_])";
                ++i;
                continue;
            }
        }
        translated += pattern[i];
    }
    return translated;
}

static std::regex compile_ere(const std::string& s) {
    return std::regex(translate_nano_boundaries(s),
                      std::regex::extended | std::regex::optimize);
}

static bool read_quoted(std::istringstream& input, std::string& value) {
    input >> std::ws;
    if (input.get() != '"') return false;

    value.clear();
    char c;
    while (input.get(c)) {
        if (c == '"') return true;
        if (c == '\\' && input.peek() == '"') {
            input.get(c);
            value += '"';
        } else if (c == '\\' && input.peek() == '\\') {
            input.get(c);
            value += '\\';
        } else {
            value += c;
        }
    }
    return false;
}

static bool read_token_or_quoted(std::istringstream& input, std::string& value) {
    input >> std::ws;
    if (input.peek() == '"') return read_quoted(input, value);
    return static_cast<bool>(input >> value);
}

static void parse_color_spec(const std::string& spec, ColorRule& cr) {
    std::vector<std::string> parts;
    std::string cur;
    for (char c : spec) {
        if (c == ',') { parts.push_back(cur); cur.clear(); }
        else cur += c;
    }
    parts.push_back(cur);

    std::vector<std::string> colors;
    for (auto& p : parts) {
        if (p == "bright") cr.bold = true;
        else if (p == "bold") cr.bold = true;
        else if (p == "italic") cr.italic = true;
        else colors.push_back(p);
    }
    if (colors.size() >= 1) {
        bool br;
        cr.fg = color_from_name(colors[0], br);
        if (br) cr.bold = true;
    }
    if (colors.size() >= 2) {
        bool background_bright = false;
        cr.bg = color_from_name(colors[1], background_bright);
        if (background_bright) cr.bold = true;
    } else {
        cr.bg = -1;
    }
}

std::vector<Syntax> load_nanorc(const std::string& path) {
    std::vector<Syntax> out;
    std::ifstream f(path);
    if (!f) return out;

    std::string line;
    Syntax* cur = nullptr;
    while (std::getline(f, line)) {
        size_t a = line.find_first_not_of(" \t\r");
        if (a == std::string::npos) continue;
        line = line.substr(a);
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "syntax") {
            Syntax s;
            if (!read_token_or_quoted(iss, s.name)) continue;
            std::string frx;
            if (read_quoted(iss, frx)) {
                try {
                    s.file_re = compile_ere(frx);
                    s.has_file_re = true;
                } catch (const std::regex_error&) {
                    s.has_file_re = false;
                }
            }
            out.push_back(std::move(s));
            cur = &out.back();
        } else if (cmd == "header" && cur) {
            std::string rx;
            if (read_quoted(iss, rx)) {
                try {
                    cur->header_res.push_back(compile_ere(rx));
                } catch (const std::regex_error&) {
                    // Keep other valid header matchers for this syntax.
                }
            }
        } else if (cmd == "color" && cur) {
            std::string spec;
            if (!(iss >> spec)) continue;
            std::string rx;
            if (!read_quoted(iss, rx)) continue;

            ColorRule cr;
            parse_color_spec(spec, cr);
            try {
                cr.re = compile_ere(rx);
                cur->rules.push_back(std::move(cr));
            } catch (const std::regex_error&) {
                // An invalid rule must not prevent other syntax rules from loading.
            }
        }
        // include / magic / linter / formatter are not implemented yet.
    }
    return out;
}

const Syntax* pick_syntax(const std::vector<Syntax>& syns,
                          const std::string& filename,
                          const std::string& first_line) {
    for (const auto& s : syns)
        if (s.has_file_re && !filename.empty() &&
            std::regex_search(filename, s.file_re)) return &s;
    for (const auto& s : syns) {
        if (first_line.empty()) continue;
        for (const auto& header_re : s.header_res)
            if (std::regex_search(first_line, header_re)) return &s;
    }
    for (const auto& s : syns)
        if (s.name == "default") return &s;
    return nullptr;
}
