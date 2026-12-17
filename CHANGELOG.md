# Changelog

## [0.4.0]

### Features

- leave taps to Termux by not enabling mouse tracking there (655624c0)
- honor Ctrl-S, Ctrl-X and Ctrl-F in Normal mode (a8f25da5)
- bind Ctrl-C to cancel prompts and close dialogs (d8cf5d74)
- bind Ctrl-G to the help window in every mode (5f1a3113)

### Fixes

- keep footer hints visible on narrow terminals (56b27ffa)


## [0.3.0]

### Features

- add Esc C and Esc H as touch-friendly config and help keys (d336c290)

### Documentation

- add navi(1) man page (46c14972)

### Maintenance

- validate man page rendering and staged install (8142a3ba)
- add install/uninstall targets shipping binary, man page, and syntax files (d98b6c63)


## [0.2.0]

### Features

- add mouse support (click to position cursor, wheel to scroll) (817ee703)
- show detected syntax type in status bar (5958b8d8)
- add :help scrollable key-binding cheat sheet (6a9d53c1)
- add :syntax on/off command (9631fc61)
- add :e and :e! for opening and reloading files with unsaved-change guard (fdc4983f)
- add n/N search repeat with forward and backward wrap-around (a9068aa1)
- add undo/redo with full-snapshot history (u and Ctrl-R) (0defac22)
- implement auto-indent for Enter, o, and O (0617e297)

### Fixes

- clamp config menu width to screen and guard window creation (e4bf41a2)
- clamp :help window width to screen and guard window creation (c6236126)
- search the current line's other segment when n/N wraps around (b7946f20)
- use raw terminal mode so Ctrl-S/Ctrl-Q reach the editor (8a50b960)
- remove stray character at end of buffer.cpp breaking compilation (43aecd5d)

### Documentation

- add README with features, keys, config, and honest limitations (85f45d15)
- add syntax/README with GNU nano provenance note (6bd6183d)
- add atomic commit discipline rule to AGENTS.md (790d361d)
- adapt AGENTS.md to navi and add SemVer Forge versioning boundary (d0bb64c5)
- added AGENTS.md temp placeholder (430c0104)

### Maintenance

- add build workflow for ubuntu-latest (f42f9105)
- add PREFIX support, compile-time syntax dir, and syntax/ guard to makefile (f0c3573a)
- add .gitignore (877a44fb)
- initialize SemVer Forge project configuration (41aa6b6e)


All notable changes to this project are documented in this file.
