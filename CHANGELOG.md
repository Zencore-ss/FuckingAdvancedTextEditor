# Changelog

## [0.9.1]

### Fixes

- align build pipeline with repository-root Termux packaging (e5660312)

### Documentation

- append development documentation audit to notebook (934571b4)
- record proposed FATE roadmap improvements (e65b6212)
- clarify package manager installation verification (5dd21a3e)
- synchronize editor controls and limitations (8ed11bda)

### Maintenance

- Remove test build dispatcher from CI workflow (411fa77a)


## [0.9.0]

### Features

- add interactive build actions and native Termux packaging (17aa1c01)
- indent and unindent the current line or marked region (9aeaad0d)
- mark, highlight, copy, cut, delete and paste text regions (6b20e51c)
- support Ctrl-Home and Ctrl-End document navigation (62fee379)

### Fixes

- fixed a buildvscript bug (c7424228)
- expose wide-character ncurses APIs in build and render tests (e46e1ad7)
- allow forced builds with the bundled syntax directory (32542bf8)

### Documentation

- vuild log (7841f236)
- synchronize help, settings, tools and manual with implemented behavior (27a15f90)

### Maintenance

- v0.8.1 (eaf828e6)


## [0.8.1]

### Fixes

- expose ncurses wide-character APIs on Termux (0b320530)
- resolve checkout before Zsh changes $0 inside functions (8a8ec539)
- append output to build.log across runs (dda78558)

### Maintenance

- stream FATE build output and errors to build.log (92fbc0aa)


## [0.8.0]

### Features

- switch buffers with Alt+arrows and Ctrl-N/P in either mode (fe7f22ec)

### Fixes

- preserve CRLF bytes during bracketed paste reads (9cf8ff13)
- reveal short lines after horizontal scrolling (961135f9)
- verify settings round trip and report save failures (371d0aac)
- keep modal cursor hidden across settings redraws (7bad1402)
- insert bracketed clipboard paste as a single literal edit (f1585738)
- keep the cursor at the edit when hard wrapping (0312b604)
- align rendered cursor with buffer positions (b1cc5e10)
- refuse unsafe file replacements and unreadable startup buffers (ea84f9f7)
- preserve existing line endings and final newlines (39a4b882)

### Documentation

- clarify settings, wrapping and file handling limitations (cc308987)
- list six accepted editor features on the roadmap (82a7ffa3)
- limit AGENTS.md to AI contribution rules (46526907)
- record FATE audit and Termux resize observations (bf674d62)

### Maintenance

- align footer regression coverage with recovered shortcuts (fa892186)
- reconcile main ancestry with recovered FATE history (da7312d5)
- reconcile recovered FATE work with development (632d9239)
- ran svf next. no version bump made (a1cc9a7a)


## [0.7.0]

### Features

- add a persistent display-only soft wrap option to F2 (e6ec486f)
- map wrapped display rows to source lines for rendering, navigation and clicks (d7203f6b)
- expose confirmed, undoable whitespace tools in the settings menu (9832d59d)
- wrap Help entries to the terminal width and keep scroll guidance visible (6bd8bc76)

### Fixes

- stage saves privately and preserve existing file access bits (6572cfd8)
- keep the cursor valid and undo history intact across whitespace commands (25ceee2a)
- preserve settings feedback when leaving F2 and :config (21e31813)
- show complete shortcuts for the active editing mode and terminal width (3910c0f8)
- use light text on the status bar with a standard terminal color fallback (e57b8b8d)
- require explicit discard before closing an unsaved buffer (a7456e8f)
- report cancelled and failed saves and keep the edited buffer open (d02c5da9)
- preserve the original file on incomplete writes and temporary file conflicts (ac744a15)

### Maintenance

- v0.6.2 (7a34e3f4)


## [0.6.2]

### Fixes

- preserve saved Termux mouse setting (3b8e09f9)
- resolve config home from account database (88525405)
- restore executable permission on build script (b1c1587e)
- preserve original FATE build rules after source relocation (4591be9b)
- correct FATE identity strings and repository guidance (c1cd8cf0)
- correct FATE install paths and custom flag handling (fcd2ec74)
- preserve FATE syntax paths with custom compiler flags (13b64551)

### Documentation

- restore exact agent notebook heading (2bfd5d65)
- define protected version files and owner authority (236eb0b4)
- correct FATE syntax path and configuration manual (21534ae9)
- remove unsupported FATE platform and path claims (707b03f1)
- correct FATE contributor guidance and section structure (65423786)
- AGENT-NOTEBOOK.md (6259aedf)
- clarify SemVer Forge and notebook governance (ce6a5188)
- archive original Navi design prompt and terminal recording (8e8b8e93)
- align roadmap and verify syntax build flags (2dfd741d)
- correct FATE repository layout guidance (13f10bba)
- document FATE identity and preserve nano provenance (7f6dcc91)

### Maintenance

- point static analysis at FATE source directory (5f08ced1)
- move historical Navi artifacts into archive (6f65a1d7)
- move historical Navi artifacts into archive (8d5cd576)
- establish FATE source and nano asset layout (ee90c03f)
- upped the version. ps do not manualy update changelog (98034a6e)


## [0.6.1]

### Fixes

- validate persisted numeric settings (81496664)
- load syntax from application directory (dfc0f2b3)
- remove syntax path from user config (ee3ed471)
- make syntax directory application-owned (50f80493)
- release glob state when syntax path has no matches (3593db0d)
- replace settings layout with adaptive wrapped detail panel (9ee6532a)
- fall back from stale nanorc paths to readable syntax directories (0309ca45)
- remove undocumented normal-mode menu aliases (a26216a0)
- show consistent global help and settings shortcuts (b90c40b3)
- guard help scrolling and remove terminal-dependent shortcut chords (b6d69950)
- prevent settings text clipping on narrow terminals (6cf18f31)
- report syntax discovery and reload failures (faefdbd8)
- keep settings guidance inside dialog borders (28bb2444)
- redraw terminal dialogs after resize and show menu controls (307bd536)
- accept bare nanorc syntax names (ef3c2085)

### Documentation

- document application-owned syntax path (3e15377d)
- remove obsolete nanorc path setting (950683cd)
- remove obsolete nanorc user setting (a88874ce)
- document application-owned syntax directory (c75dd53e)
- align manpage keybindings with current controls (c4a74a73)
- remove obsolete keybinding references (cf40cc49)
- record syntax fallback regression coverage (7a6cdcdb)
- record Termux syntax discovery evidence and settings repair (4dceba2e)
- document nanorc fallback behavior (f5a7fa62)
- explain syntax path validation and platform fallback (a413e266)
- clarify global settings shortcut and help navigation (ce3ff863)

### Maintenance

- Version bump (24d1f53d)
- exercise bundled syntax discovery and loading (6b5c4a0a)
- exercise bundled syntax discovery and loading (8c934808)
- correct config bounds fixture (ab863d9b)
- cover config bounds and syntax ownership (b87467d7)
- verify syntax path is not user-configurable (63ddd6fe)
- run Termux syntax path fallback regression test (55b6c058)
- cover stale Linux nanorc path fallback on Termux (4280e0de)
- correct bare awk filename regex fixture (5e748e3d)
- correct bare awk filename regex fixture (a2ecc813)
- cover bare nanorc syntax declarations (b00ea27d)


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
