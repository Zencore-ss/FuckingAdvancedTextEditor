#include "config.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main() {
    char temp_template[] = "/tmp/fate-config-test-XXXXXX";
    char* temp_root = mkdtemp(temp_template);
    if (!temp_root) {
        std::cerr << "could not create temporary test directory\n";
        return 1;
    }

    const std::filesystem::path root(temp_root);
    const std::filesystem::path home = root / "home";
    const std::filesystem::path spoofed_home = root / "spoofed-home";
    const std::filesystem::path prefix =
        root / "data" / "data" / "com.termux" / "files" / "usr";
    const std::filesystem::path syntax_dir =
        prefix / "share" / "fate" / "syntax";
    std::filesystem::create_directories(home / ".config" / "fate");
    std::filesystem::create_directories(spoofed_home / ".config" / "fate");
    std::filesystem::create_directories(syntax_dir);

    {
        std::ofstream config(home / ".config" / "fate" / "fate.conf");
        config << "nanorc /usr/share/nano/*.nanorc\n";
        config << "tab_width 8\n";
        config << "text_width 120\n";
        config << "soft_wrap 1\n";
        config << "line_numbers 0\n";
        config << "syntax_on 1\n";
        config << "mouse 1\n";
    }
    {
        std::ofstream config(spoofed_home / ".config" / "fate" / "fate.conf");
        config << "tab_width 2\n";
    }

    setenv("HOME", spoofed_home.c_str(), 1);
    setenv("PREFIX", prefix.c_str(), 1);

    bool ok = true;
    const std::string account_home = config_home_directory();
    ok &= !account_home.empty();
    ok &= account_home != spoofed_home.string();

    Config cfg = load_config_from_home(home.string(), false);
    const std::string expected = (syntax_dir / "*.nanorc").string();

    ok &= cfg.tab_width == 8;
    ok &= !cfg.line_numbers;
    ok &= cfg.syntax_on;
    ok &= cfg.text_width == 120;
    ok &= cfg.soft_wrap && !cfg.hard_wrap;
    ok &= cfg.mouse;
    ok &= default_nanorc_path() == expected;

    cfg.syntax_name = "shell";
    ok &= save_config_to_home(cfg, home.string());

    std::ifstream saved(home / ".config" / "fate" / "fate.conf");
    std::ostringstream contents;
    contents << saved.rdbuf();
    const std::string saved_text = contents.str();
    ok &= saved_text.find("soft_wrap 1\n") != std::string::npos;
    ok &= load_config_from_home(home.string()).soft_wrap;
    ok &= saved_text.find("nanorc") == std::string::npos;
    ok &= saved_text.find("tab_width 8") != std::string::npos;
    ok &= saved_text.find("syntax shell") != std::string::npos;

    {
        std::ofstream config(home / ".config" / "fate" / "fate.conf");
        config << "tab_width 6\n";
    }
    const Config termux_default = load_config_from_home(home.string(), false);
    ok &= !termux_default.mouse;
    ok &= !termux_default.soft_wrap;

    {
        std::ofstream config(home / ".config" / "fate" / "fate.conf");
        config << "tab_width 6\n";
        config << "mouse 0\n";
    }
    const Config saved_disabled = load_config_from_home(home.string(), false);
    ok &= !saved_disabled.mouse;

    {
        std::ofstream config(home / ".config" / "fate" / "fate.conf");
        config << "tab_width 0\n";
        config << "text_width 900\n";
    }
    const Config bounded = load_config_from_home(home.string());
    ok &= bounded.tab_width == 1;
    ok &= bounded.text_width == 512;

    for (bool enabled : {false, true}) {
        Config flags;
        flags.line_numbers = flags.auto_indent = flags.syntax_on = flags.expand_tab =
            flags.hard_wrap = flags.soft_wrap = flags.mouse = enabled;
        flags.tab_width = 7;
        flags.text_width = 124;
        ok &= save_config_to_home(flags, home.string());
        const Config restored = load_config_from_home(home.string(), !enabled);
        ok &= restored.line_numbers == enabled && restored.auto_indent == enabled &&
            restored.syntax_on == enabled && restored.expand_tab == enabled &&
            restored.hard_wrap == enabled && restored.soft_wrap == enabled &&
            restored.mouse == enabled && restored.tab_width == 7 &&
            restored.text_width == 124 && restored.syntax_name.empty();
    }

    ok &= !save_config_to_home(cfg, "");
    ok &= !save_config_to_home(cfg, "relative-home");

    if (!ok) {
        std::cerr << "config load/save, account-home resolution, mouse default, or syntax path test failed\n"
                  << "account home: " << account_home << "\n"
                  << "expected syntax path: " << expected << "\n"
                  << "actual syntax path:   " << default_nanorc_path() << "\n"
                  << "saved config:\n" << saved_text;
    }

    std::filesystem::remove_all(root);
    return ok ? 0 : 1;
}
