#include "config.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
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
        std::ofstream syntax(syntax_dir / "sh.nanorc");
        syntax << "syntax sh \"\\\\.sh$\"\n";
    }
    {
        std::ofstream config(home / ".config" / "navi" / "navi.conf");
        config << "nanorc /usr/share/nano/*.nanorc\n";
    }

    setenv("HOME", home.c_str(), 1);
    setenv("PREFIX", prefix.c_str(), 1);

    const Config cfg = load_config();
    const std::string expected =
        (syntax_dir / "*.nanorc").string();

    const bool ok = cfg.nanorc_path == expected;
    if (!ok) {
        std::cerr << "stale Linux nanorc path was not replaced\n"
                  << "expected: " << expected << "\n"
                  << "actual:   " << cfg.nanorc_path << "\n";
    }

    std::filesystem::remove_all(root);
    return ok ? 0 : 1;
}
