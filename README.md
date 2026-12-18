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
- Multiple buffers: `navi *.cpp docs/*.md` opens them all; F3/F4 or
  `:n` / `:prev` to switch, `^X` / `:q` closes one buffer
- `:e <file>` to open another file, `:e!` to discard and reload
- `:syntax on|off` to toggle highlighting at runtime
- `:syntax <name>` to force a syntax, settings-menu row to pick one when
  the editor is opened without a file
- Long lines scroll horizontally - the view follows the cursor
- Optional hard wrap (nano-style fill) at a configurable text width
- `:entab` / `:detab` - convert leading spaces to tabs and back (both
  ways), `:trim` - strip trailing whitespace from the whole document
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

## Opening files

Multiple files: `navi a.txt b.txt` - or `navi *`, `navi */*`, `navi "*/*"`.
The shell expands globs, and navi expands quoted ones itself (sorted);
directories are skipped. Each file gets its own buffer with its own
cursor, scroll, undo history, and clipboard. F3/F4 switch buffers,
`:n` / `:prev` do the same, and `^X` / `:q` close the current buffer
(quitting on the last one). Every file is loaded into memory at startup.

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
    :syntax <name>   Force syntax (:syntax auto detects again)
    :entab / :detab  Leading spaces <-> tabs (whole file)
    :trim      Remove trailing whitespace (whole file)
    :config  Open settings menu
    :help    Key-binding cheat sheet

## Configuration

navi stores settings in `~/.config/navi/navi.conf` (written automatically
when you save settings from the F2 menu). Options:

    tab_width     integer, 1-16, default 4
    line_numbers  0 or 1, default 1
    auto_indent   0 or 1, default 1
    syntax_on     0 or 1, default 1
    expand_tab    0 or 1, default 1 (Tab key inserts spaces vs a tab char)
    hard_wrap     0 or 1, default 0 (break lines at text_width while typing)
    text_width    integer, 8-512, default 80
    syntax        syntax name to force, empty = auto-detect from file name
    mouse         0 or 1, default 1 (0 on Termux)
    nanorc        glob path of syntax files, default <syntax dir>/*.nanorc

Navi validates the configured `nanorc` glob before using it. If a
saved path no longer matches readable syntax files (for example, a Linux
`/usr/share/nano/*.nanorc` path carried into Termux), it falls back to the
compiled `NAVI_SYNTAX_DIR`, then `$PREFIX/share/navi/syntax/*.nanorc`,
then the standard Linux `/usr/share/navi/syntax/*.nanorc` location.
The check runs as Navi's current user, so unreadable files are not treated
as available syntax definitions.

## Syntax highlighting

navi bundles the syntax definition files from GNU nano in the `syntax/`
directory. These files are copied verbatim and are licensed under the
GNU GPL v3 - see LICENSE and syntax/README for the full text. navi's own
source code is also GPL-3.0, so the entire repository is a single license.

## Known limitations

- Cursor movement is byte-based - wide CJK characters count as multiple
  columns and cursor position may drift
- No soft wrap yet - long lines scroll horizontally instead; hard wrap
  (`hard_wrap` + `text_width`) breaks lines while typing. Soft wrap is
  planned (see docs/ROADMAP.md)
- Hard wrap counts columns in bytes and does not break lines that have no
  space inside the limit
- Search has no replace; `^F` and `:/pattern` find matches with n/N repeat
- Very large files (>100MB) will be slow - no gap buffer, no lazy load
- macOS and some BSDs have no /proc/self/exe - path discovery relies on
  argv[0] or the compile-time NAVI_SYNTAX_DIR macro; moving the binary
  away from its syntax/ folder will break highlighting there
- Mouse wheel scrolling cannot be verified on all terminals; click-to-move
  uses the standard xterm SGR mouse protocol

These are documented honestly rather than hidden.
