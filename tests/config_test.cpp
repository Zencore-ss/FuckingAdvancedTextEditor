#include "config.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main() {
    char temp_template[] = "/tmp/navi-config-test-XXXXXX";
    char* temp_root = mkdtemp(temp_template);
    if (!temp_root) {
        std::cerr << "could not create temporary test directory\n";
        return 1;
    }

    const std::filesystem::path root(temp_root);
    const std::filesystem::path home = root / "home";
    const std::filesystem::path prefix =
        root / "data" / "data" / "com.termux" / "files" / "usr";
    const std::filesystem::path syntax_dir =
        prefix / "share" / "navi" / "syntax";
    std::filesystem::create_directories(home / ".config" / "navi");
    std::filesystem::create_directories(syntax_dir);

    {
        std::ofstream config(home / ".config" / "navi" / "navi.conf");
        config << "nanorc /usr/share/nano/*.nanorc\n";
        config << "tab_width 8\n";
        config << "text_width 120\n";
        config << "line_numbers 0\n";
        config << "syntax_on 1\n";
    }

    setenv("HOME", home.c_str(), 1);
    setenv("PREFIX", prefix.c_str(), 1);

    Config cfg = load_config();
    const std::string expected =
        (syntax_dir / "*.nanorc").string();

    bool ok = true;
    ok &= cfg.tab_width == 8;
    ok &= !cfg.line_numbers;
    ok &= cfg.syntax_on;
    ok &= cfg.text_width == 120;
    ok &= default_nanorc_path() == expected;

    cfg.syntax_name = "shell";
    ok &= save_config(cfg);

    std::ifstream saved(home / ".config" / "navi" / "navi.conf");
    std::ostringstream contents;
    contents << saved.rdbuf();
    const std::string saved_text = contents.str();
    ok &= saved_text.find("nanorc") == std::string::npos;
    ok &= saved_text.find("tab_width 8") != std::string::npos;
    ok &= saved_text.find("syntax shell") != std::string::npos;

    {
        std::ofstream config(home / ".config" / "navi" / "navi.conf");
        config << "tab_width 0\\n";
        config << "text_width 900\\n";
    }
    const Config bounded = load_config();
    ok &= bounded.tab_width == 1;
    ok &= bounded.text_width == 512;

    if (!ok) {
        std::cerr << "config load/save or application syntax path test failed\n"
                  << "expected syntax path: " << expected << "\n"
                  << "actual syntax path:   " << default_nanorc_path() << "\n"
                  << "saved config:\n" << saved_text;
    }

    std::filesystem::remove_all(root);
    return ok ? 0 : 1;
}
