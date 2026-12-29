# fate

A terminal text editor. nano's approachability, vi's modal power, and a
cohesive pastel color palette.

<!-- A current FATE terminal recording will be added after the demo is refreshed. -->

## Features

- Insert mode by default (nano-style)
- Esc -> Normal mode with hjkl, w/b, 0/$, gg/G, dd/yy/p, x, u/^R, :wq (vi-style)
- Undo and redo (full-snapshot history, `u` / `^R`)
- Syntax highlighting using a subset of GNU nano’s nanorc syntax
- Bundled syntax files - no external nano install required
- Cohesive Catppuccin Mocha-inspired color palette
- Runtime settings (Alt+C / F2) and buffer tools (Alt+T / F5)
- Per-buffer text marking, clipboard, region deletion and line indentation
- Auto-indent on Enter, `o`, and `O`
- Literal, case-sensitive search within the current buffer with wrap-around;
  repeat with `n` / `N` in Normal mode
- Multiple buffers: `fate *.cpp docs/*.md` opens them all; Ctrl-N/Ctrl-P or
  `:n` / `:prev` to switch, `^X` / `:q` closes one buffer
- `:e <file>` replaces the current buffer with another existing file;
  `:e` reloads it, and `:e! [file]` permits discarding unsaved changes
- `:syntax on|off` to toggle highlighting at runtime
- `:syntax <name>` or the Settings Syntax row forces a syntax; select Auto
  or run `:syntax auto` to restore detection
- Long lines scroll horizontally by default. F2 offers display-only soft wrap.
- Optional hard wrap (nano-style fill) at a configurable text width
- `:entab` converts indentation to tabs, `:detab` expands every tab to
  spaces, and `:trim` strips trailing spaces and tabs. Each operation
  affects the current buffer and creates one undo step if anything changed.
- Ctrl-G or `:help` - key bindings wrap to the panel width on resize.
  Use the arrows or j/k to scroll, PgUp/PgDn for pages, Home/End to
  jump to the first or last entry, and q or Esc to close.
- Mouse support: click to position the cursor, wheel to scroll (opt in/out
  via the settings menu; off by default on Termux, so taps summon the soft
  keyboard as usual)
- File type shown in the status bar (e.g. `[c]`, `[python]`)
- Designed for Termux and desktop Linux terminals, including konsole and xterm

## Build

Termux:
    pkg install clang ncurses git
    git clone https://github.com/Zencore-ss/FuckingAdvancedTextEditor.git
    cd FuckingAdvancedTextEditor
    CXX=clang++ make
    ./fate somefile.cpp

Desktop Linux / macOS:
    git clone https://github.com/Zencore-ss/FuckingAdvancedTextEditor.git
    cd FuckingAdvancedTextEditor
    make
    ./fate somefile.cpp

Custom prefix (e.g. Homebrew or a Termux prefix):

    make PREFIX=/path/to/prefix

The build fails loudly if `nano/syntax/` is missing - the bundled .nanorc files
are required.

### Developer build and packaging

Run `./build.sh` to choose an action interactively. It detects the Termux
installation prefix and offers a native Termux package on that platform.
The script does not clone, pull, install dependencies, or change the version
by default.

    ./build.sh --build
    ./build.sh --install
    ./build.sh --termux
    ./build.sh --build --yes

`--build` rebuilds the checkout binary, `--install` builds and installs
under `PREFIX` (default `/usr/local`), and `--termux` builds a native
`.deb` without installing it. `--package` selects the native packaging
backend (currently Termux only). Each action asks for confirmation unless
`--yes` is supplied. Non-interactive builds require an explicit action
and `--yes`. Approved build output and errors are streamed live and appended
to `build.log` using Bash and `tee`; a failed build returns a nonzero exit status.

Termux packaging requires `termux-create-package` 0.12.0 or later
and `dpkg` in addition to the normal build dependencies. The manifest
is `packaging/termux.yaml`. The script stages the installation with
`make install DESTDIR=...`, includes both license files, and produces
`fate_VERSION_ARCH.deb` in the repository. The package uses the checkout's
`VERSION` and the architecture reported by `dpkg`.

    dpkg-deb -f "./fate_$(cat VERSION)_$(dpkg --print-architecture).deb" Package Version Architecture
    apt install "./fate_$(cat VERSION)_$(dpkg --print-architecture).deb"
    dpkg -S "$PREFIX/bin/fate"

Build and inspect the package from the same checkout as its binary and
manifest. A direct `make install` copies files without registering a package
with DPKG; use APT to install the `.deb` for package-manager ownership.

Other packaging backends, including Arch PKGBUILD, are not yet provided.

To explicitly request a version bump before a build, add `--bump-version`.
Versioning is owned by SemVer Forge - the `VERSION` file is never bumped by
hand: https://github.com/Zencore-ss/semver-forge

## Opening files

Multiple files: `fate a.txt b.txt` - or `fate *`, `fate */*`, `fate "*/*"`.
The shell expands globs, and fate expands quoted ones itself (sorted);
directories are skipped. Each file gets its own buffer with its own
cursor, scroll, undo history, and clipboard. In either mode, Alt+Right,
Ctrl-N or F3 selects the next buffer. Alt+Left, Ctrl-P or F4 selects the
previous one. Use Ctrl-N/P if your terminal intercepts Alt+arrows.
`:n` / `:prev` do the same, and `^X` / `:q` close the current buffer
(quitting on the last one). Every file is loaded into memory at startup.

## Keys

The shortcut row follows the current mode and shows complete key labels
that fit the terminal width. Use Ctrl-G for the shortcut guide. Ctrl-Home
and Ctrl-End jump to the beginning and end of the document in either mode
when the terminal reports the modified keys.

Insert mode:
    ^S   Save          ^X   Exit          ^K   Cut text/line
    ^U   Paste         ^F   Find          Alt+C / F2  Settings
    ^G   Help (any mode)                  Alt+T / F5  Tools
    Esc  Clear active mark; otherwise enter Normal

Normal mode:
    i    Insert        a    Append        A    Append at EOL
    I    Insert at BOL o    Open below    O    Open above
    h j k l  Move      w b    Word jumps  0 $  Line ends
    gg   File start    G    File end      x    Delete char
    dd   Cut text/line yy   Copy text/line p   Paste
    u    Undo          ^R   Redo
    ^S   Save          ^X   Exit          ^F   Find
    n    Next match    N    Previous match
    :w   Save          :q   Close if saved    :wq / :x  Save + close
    :q!  Discard edits and close the current buffer
    :e [file]   Reload or replace current buffer (:e! permits discard)
    :syntax on|off   Toggle highlighting
    :syntax <name>   Force syntax (:syntax auto detects again)
    :entab     Convert indentation to tabs (whole file)
    :detab     Expand all tabs to spaces (whole file)
    :trim      Remove trailing whitespace (whole file)
    :indent / :unindent  Adjust current or marked lines
    :config  Open settings menu
    :tools   Open tools menu
    :help    Key-binding cheat sheet

Ctrl-S, `:w`, `:wq` and `:x` prompt for a filename in an unnamed buffer.
Cancelling or entering an empty name leaves the edits open. A failed write
shows an error and keeps the buffer open, including with `:wq` and `:x`.
New files start with owner-only access. Saving an existing regular file
preserves its read, write and execute permission bits. Existing LF and CRLF
line endings (including mixed endings) and final newlines are retained.
New line breaks use the first existing separator type, or LF for a new file.
To avoid replacing filesystem links, saves to a symbolic link or a file
with multiple hard links are refused; open a regular, singly linked target
explicitly. Existing unreadable files are not opened as empty named buffers.

For unsaved edits, Ctrl-X displays a warning. Press Ctrl-X again to
discard, Ctrl-S to save and keep editing, or Esc to cancel.

### Marking and clipboard

In either mode, press Alt+A (or choose **Mark region** in Alt+T / F5
Tools), then move the cursor to highlight text. The selection is the
text between the anchor and cursor, including any crossed line separators.
Use Alt+A again or Esc to clear the mark. Ctrl-Home/End and the arrow keys
can extend the region. In Normal mode, arrows, Home/End and PgUp/PgDn
also move the cursor while a mark is active; without a mark, use the
Normal-mode movement commands. The mark and clipboard belong to the current
buffer. The status bar shows MARK while an anchor is set.

- Alt+6 copies marked text, or the current line without a mark.
- Ctrl-K cuts marked text or the current line; Normal mode dd does the same.
- Normal mode yy copies marked text or the current line.
- Alt+Delete deletes only marked text without changing the clipboard.
  With no nonempty region, it does nothing. An anchor without selected text
  also makes Alt+6 and Ctrl-K (or yy and dd) no-ops; clear the anchor to
  copy or cut a whole line.
- Ctrl-U or Normal mode p pastes a marked-region clipboard at the cursor,
  or a whole-line clipboard below the current line. Paste never implicitly
  replaces a marked region.

Ordinary typing (except Tab with a nonempty region), Backspace and Delete
keep their usual behavior and clear the mark; use Alt+Delete to remove the entire marked region.
Successful cut, copy, deletion and paste clear the mark; copy does not
modify the file. A cut, delete or paste is one undoable edit. Undo and
redo restore buffer text and cursor position but clear the mark; clipboard
contents are not part of the undo history. Region clipboard data retains
its original line separators. Modifier shortcuts require terminal support;
for deletion use forward Delete, not Backspace. Shift+Tab is not bound to
unindent; Alt+U or Tools works instead.

### Indentation

Alt+I indents and Alt+U unindents the current line or all lines touched
by a marked region in either mode. Tab also indents a nonempty marked
region. Without a region, Tab retains its normal Insert-mode behavior.
A region ending at the start of the next line excludes that next line.

Indent adds one level (spaces or a tab according to Tab width and Tab
key inserts). Unindent removes up to one tab stop of existing leading
whitespace without deleting other text. The mark remains active and the
cursor and anchor follow their original text. Indent and unindent are
also available from Alt+T / F5 Tools and the Normal-mode commands
`:indent` and `:unindent`. Each changed operation creates one undo step.

## Configuration

Open settings with Alt+C or F2 in either mode, or `:config` from Normal mode. Use Up/Down to select a row and
Left/Right to change tab width, text width (steps of four), or syntax.
Press Enter to toggle a switch or run an action. Changes take effect
immediately. Esc, q and Ctrl-C close the menu without reverting changes.

F2 and `:config` keep the most recent action's feedback visible when you
return to the editor. Select Reload nanorc to refresh syntax definitions
and see how many loaded.

### Buffer tools

Open Tools with Alt+T, F5 or `:tools` in Normal mode. Entab, Detab
and Trim apply to every line of the current buffer, even if a region
was marked. Indent and Unindent apply to marked lines or the current
line. Select an editing tool and press Enter, then y to confirm; any
other key cancels. Mark region starts or clears the mark without
confirmation. Return to Normal mode with Esc (clear an active mark
first) and press u to undo. Equivalent editing colon commands apply
without confirmation. These actions leave the file on disk untouched
until you save.

### Long lines

Turn on **F2 > Soft wrap** to display long lines across several screen
rows. The line number appears once. In Insert mode, Up/Down and PgUp/PgDn move by
screen rows. In Normal mode, use j/k. The mouse wheel also moves by
screen rows when enabled. Clicking a continuation row positions the
cursor on the original line. The status bar still shows the file's line
and byte column. Resizing, wrapping and unwrapping leave edits and undo
history untouched.

**Hard wrap** works independently. Leave it off for display-only wrapping.
After printable ASCII input (including `/`) or Tab, hard wrap checks the
entire current line. If it exceeds the byte limit, FATE replaces the last
eligible space or tab at or before the limit with a line break. The cursor
stays at the edited location, moving to the new line only if it was beyond
the split. Each input can split the line once. Internal clipboard paste and
region indentation skip this check.

External clipboard paste in Insert mode uses bracketed paste when the
terminal supports it. The entire paste is inserted in one undo step;
tabs, spacing, literal escape text (such as `\n`), UTF-8 bytes and LF/CRLF
line endings are preserved. A lone
CR from the terminal is treated as a newline using the file's preferred
separator. Auto-indent, tab expansion and hard wrap do not run on pasted
text. Incomplete or larger-than-16-MiB pastes are rejected. Terminals that
do not support bracketed paste still send individual keystrokes.

### Saved settings

FATE uses `~/.config/fate/fate.conf` under the real user's account home
from the account database, not the `HOME` or `XDG_CONFIG_HOME` environment
variables.
Settings take effect in the current session immediately; saving is not
required to apply them. Use **Save settings** in F2 to persist immediately.
FATE also saves settings on normal exit and reports write failures.

    tab_width     integer, 1-16, default 4
    line_numbers  0 or 1, default 1
    auto_indent   0 or 1, default 1
    syntax_on     0 or 1, default 1
    expand_tab    0 or 1, default 1 (Tab key inserts spaces vs a tab char)
    soft_wrap     0 or 1, default 0 (wrap display at the terminal width)
    hard_wrap     0 or 1, default 0 (break lines at text_width while typing)
    text_width    integer, 8-512, default 80
    syntax        syntax name to force, empty = auto-detect from file name
    mouse         0 or 1, default 1 (0 on Termux)

The syntax directory is application-owned and is not stored in the user
configuration. Source-tree builds use the bundled `nano/syntax/` directory.
The install target compiles the installed directory into the program,
using `$PREFIX/share/fate/syntax` on Termux and the selected install
prefix on desktop Linux.

## Syntax highlighting

fate bundles the syntax definition files from GNU nano in the `nano/syntax/`
directory. The parser supports a subset of nanorc directives. Unsupported
directives and invalid regular expressions can be skipped, so a loaded
syntax count does not guarantee that every rule works.

These files are copied verbatim and are licensed under the
GNU GPL v3 - see LICENSE and nano/syntax/README for the full text. fate's own
source code is also GPL-3.0, so the entire repository is a single license.

## Known limitations

- Direct text input and prompts accept printable ASCII; external bracketed paste preserves UTF-8. Cursor movement
  and deletion preserve whole valid UTF-8 code points. The cursor and
  horizontal scrolling use terminal cells, including tab stops. Combining
  characters and wide glyphs clipped at a viewport boundary use placeholders;
  full grapheme editing is not yet supported.
- Help, Settings and Tools respond to resizing. All require at least
  32 columns by 8 rows; enlarge the terminal or hide the on-screen keyboard.
- Hard wrap counts bytes and leaves lines without a suitable break point long.
- Search matches literal, case-sensitive substrings on individual lines
  in the active buffer; it does not search multiple buffers or support
  regex, multiline patterns or replacement. Use Ctrl-F or `:/pattern` and
  repeat with n/N in Normal mode.
- Files load in full. Undo stores full snapshots and can leave a buffer
  marked modified after restoring its saved text.
- Keybindings are fixed. External commands and plugins are unsupported.
- macOS and BSD builds have not yet been verified by this project's CI
- Mouse wheel scrolling cannot be verified on all terminals; click-to-move
  uses the standard xterm SGR mouse protocol

See the [roadmap](docs/ROADMAP.md) for planned features.
