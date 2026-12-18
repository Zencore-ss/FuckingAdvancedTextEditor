# Changelog

## [0.6.0]

### Features

- Merge pull request #14 from Zencore-ss/feat/settings-guidance-reconciled (6f206a5e)
- reconcile settings guidance and build fixes (243d014b)
- reconcile settings guidance and build fixes (ca7e16a0)
- reconcile settings guidance and build fixes (0e374188)
- reconcile settings guidance and build fixes (0aec3007)
- Merge pull request #12 from Zencore-ss/feat/responsive-dialogs (ffb865dc)
- make help and settings dialogs resize-aware (08895080)
- detect syntax from file headers (1940c5b6)
- parse nanorc header directives (4e2f7c7a)
- model nanorc header matchers (9672e90d)

### Fixes

- use escape-preserving quoted parser for color rules (f27eb6e9)
- preserve nanorc regex escapes when parsing quoted values (33d012e7)
- avoid temporary reference in settings detail (891e4e0a)
- match all nanorc headers and nano word boundaries (f08da0f0)
- retain multiple nanorc header matchers (f61e55b1)
- remove nanorc color parser leak (8d225685)
- isolate invalid nanorc regex rules (1f9dab0c)
- discover bundled syntax definitions by default (414b5551)

### Documentation

- record nanorc parser regression tests (a185b941)
- record responsive dialog behavior (e754acbb)
- record nanorc header matching fixes (8e643f92)
- record nanorc header detection (ee84dabe)
- record bundled syntax discovery fix (3ac5bacd)
- add shared agent discussion notebook (f2a88fd0)

### Maintenance

- remove unavailable CodeQL upload job (5015f510)
- add CodeQL C++ security analysis (871b131f)
- reject whitespace errors in build changes (90bb7c4f)
- add sanitizer tests and clang build (73daafb3)
- run strict analysis on development and main (a315b53c)
- scope build checks to integration and release branches (55b2b819)
- leave changelog management to SemVer Forge (724fe500)
- use a whole-word Python shebang fixture (5d10e380)
- correct nanorc regex fixtures (cd98b409)
- cover nanorc header matching and regex isolation (b5723689)
- add nanorc parser test target (10f12fa6)
- bumped version and testigg new build artifact. (8270d554)


## Unreleased

### Added

- add a `make test` target covering nanorc header matching, multiple header directives, filename priority, and invalid-regex isolation
- parse multiple nanorc `header` matchers per syntax and recognize nano word-boundary escapes in regex patterns
- detect syntax from the first line of a file

### Fixed

- discover bundled syntax definitions from the build-configured Navi syntax directory by default

## [0.5.0]

### Features

- open multiple files as switchable buffers (F3/F4, :n, :prev) (ce849e22)
- add :entab, :detab and :trim whole-buffer whitespace commands (1a1d5a0e)
- manual syntax selection via settings menu and :syntax command (b729e502)
- Tab-key choice and optional hard wrap at a configurable text width (fbbfc1fc)
- scroll horizontally through lines wider than the screen (24facfb8)
- honor Esc C and Esc H as explicit mode-independent combos (3f58906c)
- make mouse tracking opt in/out via a mouse setting (42a23035)

### Fixes

- corrected the merge conflict issues that occurred on PR#8 (38b7b162)
- truncate the line in place when splitting it (206e7760)

### Performance

- cache per-line syntax highlighting across redraws (0d88d943)

### Documentation

- document horizontal scroll, wrap settings, syntax selection, whitespace commands; add ROADMAP (c8c30dae)

### Maintenance

- replace broken autotools workflow with lint and static analysis (bc703093)
- build once in build.sh via make install (a2c8fe0a)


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
