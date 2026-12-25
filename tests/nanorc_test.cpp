#include "nanorc.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <glob.h>
#include <string>
#include <unistd.h>

static bool expect(bool condition, const char* description) {
    if (!condition) std::cerr << "FAIL: " << description << '\n';
    return condition;
}

int main() {
    char path[] = "/tmp/fate-nanorc-test-XXXXXX";
    int fd = mkstemp(path);
    if (fd < 0) {
        std::cerr << "FAIL: could not create temporary nanorc file\n";
        return 1;
    }

    const std::string source =
        "syntax \"python-test\" \"\\.py$\"\n"
        "header \"^#!.*\\<python\\>\"\n"
        "header \"^#.*python-mode\"\n"
        "color green \"\\<if\\>\"\n"
        "syntax \"shell-test\" \"\\.sh$\"\n"
        "header \"^#!.*\\<sh\\>\"\n"
        "syntax default\n"
        "color green \"valid-rule\"\n"
        "color red \"[\"\n"
        "syntax awk \"\\.awk$\"\n";

    const ssize_t written = write(fd, source.data(), source.size());
    close(fd);
    if (written != static_cast<ssize_t>(source.size())) {
        unlink(path);
        std::cerr << "FAIL: could not write temporary nanorc file\n";
        return 1;
    }

    const auto syntaxes = load_nanorc(path);
    unlink(path);

    bool ok = true;
    ok &= expect(syntaxes.size() == 4, "all syntax blocks are retained");

    const Syntax* python_header = pick_syntax(
        syntaxes, "extensionless", "#!/usr/bin/env python");
    ok &= expect(python_header && python_header->name == "python-test",
                 "first header directive matches a Python shebang");

    const Syntax* python_modeline = pick_syntax(
        syntaxes, "extensionless", "# vim: set filetype=python-mode");
    ok &= expect(python_modeline && python_modeline->name == "python-test",
                 "second header directive is retained and matched");

    const Syntax* shell_header = pick_syntax(
        syntaxes, "extensionless", "#!/bin/sh");
    ok &= expect(shell_header && shell_header->name == "shell-test",
                 "nano word-boundary escapes match shell shebang");

    const Syntax* filename_priority = pick_syntax(
        syntaxes, "script.py", "#!/bin/sh");
    ok &= expect(filename_priority && filename_priority->name == "python-test",
                 "filename matches take priority over header matches");

    const Syntax* awk_filename = pick_syntax(syntaxes, "script.awk", "");
    ok &= expect(awk_filename && awk_filename->name == "awk",
                 "bare syntax names retain their filename matcher");

    const Syntax* fallback = pick_syntax(syntaxes, "unknown", "plain text");
    ok &= expect(fallback && fallback->name == "default",
                 "default syntax remains the final fallback");

    const auto default_it = std::find_if(
        syntaxes.begin(), syntaxes.end(),
        [](const Syntax& syntax) { return syntax.name == "default"; });
    ok &= expect(default_it != syntaxes.end() && default_it->rules.size() == 1,
                 "an invalid color regex does not discard valid color rules");

    glob_t bundled{};
    const int glob_result = glob("nano/syntax/*.nanorc", 0, nullptr, &bundled);
    ok &= expect(glob_result == 0 && bundled.gl_pathc >= 20,
                 "bundled syntax files are discoverable");
    std::vector<Syntax> bundled_syntaxes;
    if (glob_result == 0) {
        for (size_t i = 0; i < bundled.gl_pathc; ++i) {
            auto loaded = load_nanorc(bundled.gl_pathv[i]);
            for (auto& syntax : loaded)
                bundled_syntaxes.push_back(std::move(syntax));
        }
    }
    globfree(&bundled);
    ok &= expect(!bundled_syntaxes.empty(),
                 "bundled syntax files produce syntax definitions");
    const Syntax* bundled_shell = pick_syntax(bundled_syntaxes, "script.sh");
    ok &= expect(bundled_shell && bundled_shell->name == "sh",
                 "bundled shell syntax matches a .sh filename");

    if (ok) std::cout << "nanorc parser tests passed\n";
    return ok ? 0 : 1;
}
