# navi

A terminal text editor. nano's approachability, vi's modal power, and a
cohesive pastel color palette.

![navi](https://zencore-ss.com) <!-- replace with a real screenshot or asciinema -->

## Features

- Insert mode by default (nano-style)
- Esc -> Normal mode with hjkl, w/b, 0/$, gg/G, dd/yy/p, x, u/^R, :wq (vi-style)
- Undo and redo (full-snapshot history, `u` / `^R`)
- nanorc-compatible syntax highlighting via GNU nano's own .nanorc files
- Bundled syntax files - no external nano install required
- Cohesive Catppuccin Mocha-inspired color palette
- Runtime config menu (F2) - no config file editing needed
- Auto-indent on Enter, `o`, and `O`
- Search with wrap-around, repeat with `n` / `N`
- `:e <file>` to open another file, `:e!` to discard and reload
- `:syntax on|off` to toggle highlighting at runtime
- `:help` - scrollable key-binding cheat sheet
- Mouse support: click to position the cursor, wheel to scroll (opt in/out
  via the settings menu; off by default on Termux, so taps summon the soft
  keyboard as usual)
- File type shown in the status bar (e.g. `[c]`, `[python]`)
- Works on Termux, konsole, xterm, desktop Linux, macOS

## Build

Termux:
    pkg install clang ncurses git
    git clone https://github.com/Zencore-ss/navi.git
    cd navi
    CXX=clang++ make
    ./navi somefile.cpp

Desktop Linux / macOS:
    git clone https://github.com/Zencore-ss/navi.git
    cd navi
    make
    ./navi somefile.cpp

Custom prefix (e.g. Homebrew or a Termux prefix):

    make PREFIX=/path/to/prefix

The build fails loudly if `syntax/` is missing - the bundled .nanorc files
are required.

### Developer build

If you build from source as a developer or maintainer, `./build.sh` runs the
whole flow in one shot on an up-to-date checkout: it bumps the version with
SemVer Forge (`svf next --yes`), builds with `make`, and on success installs
natively with `make install` (honoring `PREFIX`). If `svf` is not on your
PATH, the version bump is skipped and the script still builds and installs.

Versioning is owned by SemVer Forge - the `VERSION` file is never bumped by
hand: https://github.com/Zencore-ss/semver-forge

## Keys

Insert mode:
    ^S   Save          ^X   Exit          ^K   Cut line
    ^U   Paste         ^F   Find          F2   Config
    ^G   Help (any mode)
    Esc  Enter Normal
    Esc+C / Esc+H  Config / Help (any mode)

Normal mode:
    i    Insert        a    Append        A    Append at EOL
    I    Insert at BOL o    Open below    O    Open above
    h j k l  Move      w b    Word jumps  0 $  Line ends
    gg   File start    G    File end      x    Delete char
    dd   Cut line      yy   Copy line     p    Paste
    u    Undo          ^R   Redo
    ^S   Save          ^X   Exit          ^F   Find
    n    Next match    N    Previous match
    C    Config menu   H    Help (also F2)
    :w   Save          :q   Quit          :wq  Save + quit
    :e <file>  Open file (:e! discards changes)
    :syntax on|off   Toggle highlighting
    :config  Open settings menu
    :help    Key-binding cheat sheet

## Configuration

navi stores settings in `~/.config/navi/navi.conf` (written automatically
when you save settings from the F2 menu). Options:

    tab_width     integer, 1-16, default 4
    line_numbers  0 or 1, default 1
    auto_indent   0 or 1, default 1
    syntax_on     0 or 1, default 1
    mouse         0 or 1, default 1 (0 on Termux)
    nanorc        glob path of syntax files, default <syntax dir>/*.nanorc

navi finds the bundled `syntax/` directory relative to the binary
(`/proc/self/exe`) on Linux and Termux, falling back to the directory in
`argv[0]` and then the compile-time `NAVI_SYNTAX_DIR` macro. On macOS and
some BSDs there is no `/proc/self/exe`; keep the binary next to its
`syntax/` folder or build with `PREFIX` pointing at the headers/libs.

## Syntax highlighting

navi bundles the syntax definition files from GNU nano in the `syntax/`
directory. These files are copied verbatim and are licensed under the
GNU GPL v3 - see LICENSE and syntax/README for the full text. navi's own
source code is also GPL-3.0, so the entire repository is a single license.

## Known limitations

- Cursor movement is byte-based - wide CJK characters count as multiple
  columns and cursor position may drift
- Search has no replace; `^F` and `:/pattern` find matches with n/N repeat
- Very large files (>100MB) will be slow - no gap buffer, no lazy load
- macOS and some BSDs have no /proc/self/exe - path discovery relies on
  argv[0] or the compile-time NAVI_SYNTAX_DIR macro; moving the binary
  away from its syntax/ folder will break highlighting there
- Mouse wheel scrolling cannot be verified on all terminals; click-to-move
  uses the standard xterm SGR mouse protocol

These are documented honestly rather than hidden.
