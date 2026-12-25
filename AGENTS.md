# AGENTS.md — FATE

This file defines the operating rules for any AI agent, coding assistant, automation, or human contributor working in this repository.

The short version: **do the requested work, preserve the project, respect the SemVer Forge versioning boundary, keep the docs honest, and do not rewrite the universe because someone asked for one function, and read the Agent Notebook.**

## Repository Ownership and Protected Files

The repository owner is the final authority over repository policy and project direction. The repository owner reserves the right to override, overrule, or overturn any repository rule at their discretion, provided the resulting direction is not harmful, hateful, exploitative, illicit, or unethical. The repository owner may remove, delete, or archive any repository under their control at any time, at their discretion. Agents and code-review systems must recognize this authority; repository rules do not supersede the repository owner's explicit direction.

### Externally Owned Version Files: `CHANGELOG.md` and `VERSION`

`CHANGELOG.md` and `VERSION` are externally owned, version-management-controlled files. `CHANGELOG.md` is maintained by SemVer Forge from commit history; `VERSION` is maintained by the configured version-management system.

No contributor, coding agent, automation, or code-review process may manually alter either file. The only exceptions are the repository owner and the authorized owner/operator of the version-management system. Agents must not manually edit, regenerate, normalize, recreate, or stage changes to either file. Routine updates performed by the authorized version-management system are permitted. If either file appears incorrect or out of sync, report the discrepancy and stop; do not repair it manually. Accurate conventional commit messages are the source material for generated changelog entries.

## 1. Prime Directive

Make the smallest responsible change that fully satisfies the task. Avoid unnecessary rewrites, broad refactors, file renames, architecture swaps, dependency changes, or style churn unless the requested task clearly requires them.

Do not treat a narrow request as permission to redesign unrelated systems.

## 2. Project Identity

**FATE (Fucking Advanced Text Editor)** is a terminal text editor: a deliberate hybrid of nano and vi, written in C++17 on top of ncurses/ncursesw, with bundled syntax highlighting and a cohesive Catppuccin Mocha-inspired color palette.

- **nano's half:** modeless insert-by-default, visible shortcut footer, Ctrl-S save, Ctrl-X exit, Ctrl-K / Ctrl-U line cut/paste, nanorc-compatible syntax highlighting.
- **vi's half:** Esc drops into Normal mode with hjkl motions, w/b word movement, gg/G file jumps, dd/yy/p line operations, x delete, :wq.
- **Targets:** Termux, konsole, xterm, and desktop Linux. Works out of the box after `make` — no external config files, no nano install required.
- **Provenance:** the `nano/syntax/` directory contains `.nanorc` files copied verbatim from GNU nano (GPL-3.0). The whole repository is GPL-3.0 as a consequence.

Project-specific goals and architecture are documented in the repository itself; `docs/ROADMAP.md` records accepted future work. Historical source prompts, if retained under `docs/archive/`, are archival context rather than current implementation specifications.

## 3. Scope Control

Before changing files, identify the actual requested scope.

Good behavior:
- Read relevant files and project instructions first.
- Determine the smallest safe implementation path.
- Modify only files related to the task.
- Preserve existing public behavior unless the task requires changing it.
- Keep unrelated formatting changes out of the patch.
- Explain any necessary larger change before making it.

Bad behavior:
- Rewriting modules for a small feature.
- Renaming files without need.
- Reorganizing directories without need.
- Replacing working code because it is not your preferred style.
- Introducing dependencies without justification.
- Breaking existing behavior while chasing elegance.

## 4. No Rewrite-the-Universe Rule

A full rewrite is forbidden unless the existing implementation is nonfunctional and cannot reasonably be repaired, contains serious security/data-loss risks, the task explicitly requests it, or the maintainer approves it after the need is documented.

If a rewrite seems necessary, document what is broken, why a minimal patch is insufficient, affected files, behavior to preserve, and migration or rollback path. Do not silently rewrite core systems.

## 5. Preservation Rule and Syntax Provenance

Do not delete, rename, relocate, or archive files merely because they are ugly, unfamiliar, or inconsistent with personal preference. If removal or archival is genuinely necessary, explain why and obtain maintainer approval unless explicitly authorized.

The `.nanorc` files under `nano/syntax/` (including `nano/syntax/extra/`) are copied verbatim from GNU nano and licensed under the GNU GPL v3. They are third-party provenance material, not FATE-authored code:

- Do not edit, reformat, prune, or "clean up" them. If a syntax definition must change, that is a maintainer decision.
- Do not remove the GPL-3.0 license obligations that come with them. `LICENSE` must stay GPL-3.0 as long as these files are bundled.
- If `nano/syntax/` files are ever refreshed from upstream nano, that refresh must be its own focused change, clearly described as such in the commit message.

## 6. Versioning: SemVer Forge Ownership

The root `.semver-forge.toml` makes SemVer Forge the authority for version state. Do not manually edit `VERSION`, version values, tags, or SemVer Forge versioning rules. SemVer Forge project identity metadata may be updated when the maintainer explicitly approves an application rename; do not change version policy, baseline, or synchronization behavior as part of that metadata update.

SemVer Forge derives version bumps from commit history and configured conventional commit types. Write accurate, specific commit messages. Do not manually perform a version bump or duplicate SemVer Forge's work.

## 7. Changelog: Commit History Is the Source

`CHANGELOG.md` belongs to SemVer Forge. It is generated from commit history, so commit messages are the changelog's source material. Do not edit, regenerate, or otherwise modify `CHANGELOG.md` manually. Keep commit subjects and bodies factual, specific, and useful. A vague or careless commit message becomes a vague or careless changelog entry.

## 8. Documentation Must Stay Current

If a change affects behavior, usage, configuration, architecture, build steps, dependencies, or developer workflow, update the relevant documentation in the same change set. Known documentation surfaces for this project:

- `docs/ROADMAP.md` — accepted future work.
- `docs/archive/` — historical source artifacts; preserve their contents unless explicitly asked to revise them.
- `README.md` — when it exists, it must match actual keybindings, build steps, and features.
- The in-editor footer/help line in `src/render.cpp` — must list only shortcuts that actually work.

Do not claim documentation is current without checking it against the implementation.

## 9. Runtime and Interface Integrity

Every exposed command, keybinding, config option, or user-facing control must have honest operational behavior. It must be implemented, explicitly disabled, intentionally hidden, or clearly documented as unsupported. Active dead placeholders are prohibited. Validate inputs and report errors clearly.

Known limitations must be checked against current implementation and documented in `README.md` and `fate.1`. Do not carry forward stale limitations from historical design material. Current known limitations include byte-based cursor movement, no soft wrap, and no search-and-replace.

## Write Authorization

Commands that mutate project files, configuration, Git state, build outputs, or other persistent state MUST be interactive by default. Before performing a write, the command MUST clearly describe the proposed mutation and ask the user for authorization. A command MAY provide a `--yes` option to explicitly authorize the proposed writes without prompting. Do not use a dry-run CLI mode as a substitute for write authorization. Read-only inspection commands remain non-interactive unless they are about to cross into a mutating operation.

## 10. Build, Testing, and Validation

The project builds with a single command and includes parser/configuration regression tests. Run the most relevant available checks before finishing:

```bash
make clean && make
```

The build must compile cleanly with `-Wall -Wextra` (already set in the `makefile`); new warnings introduced by a change are defects to fix, not noise to ignore.

fate is an interactive ncurses application, so automated smoke testing is limited. Where practical:

- Verify the binary launches and renders with a real file argument in a terminal (or a pty); `TERM` must be set to something adequate (e.g. `xterm-256color`).
- Verify behavior on the stated targets when available: Termux, konsole, xterm, desktop Linux. State explicitly which targets were actually tested and which were not.
- When touching the nanorc parser, load the bundled `nano/syntax/` files and confirm highlighting rules compile without errors.

Do not run mutating commands unless authorized. If a check cannot run, state that clearly. Never claim builds or tests passed unless actually run.

## 11. Lint and Style Rules

Follow the existing C++17 style in the repository: the module layout (`src/fate.cpp`, `src/palette`, `src/nanorc`, `src/buffer`, `src/config`, `src/render`), the header/implementation pairing, and the naming and formatting already present. Preserve behavior while fixing lint or warning issues. Avoid unrelated formatting churn.

## 12. Dependency Rules

The only external dependency is ncursesw. Do not add dependencies casually. Verify necessity, maintenance, availability on the stated targets (especially Termux), correct linkage in the `makefile` (`LDLIBS`, `CXXFLAGS`), and documentation impact. Do not replace a dependency or build backend solely because another option is preferred.

## 13. File and Naming Rules

Do not rename or move files unless necessary or explicitly requested. When authorized, update every affected reference: the `makefile` `SRCS`/`HDRS` lists, `#include` directives, the syntax directory selection in `src/config.cpp`, and documentation.

Note that the makefile is lowercase (`makefile`, not `Makefile`); keep it that way unless the maintainer decides otherwise.

## 14. Security and Safety Rules

Treat input, paths, environment variables, subprocess arguments, and file contents as trust boundaries.

- Never commit secrets, tokens, private keys, or credentials.
- Validate paths before destructive or privileged operations.
- Use safe APIs (the buffer's atomic save via temp file + rename is the pattern to preserve).
- Do not execute untrusted serialized data or downloaded code.
- Avoid logging secrets or sensitive user data.
- Ask before destructive operations or security-boundary changes.

## 15. Git and Commit Hygiene

Keep changes focused and reviewable. Do not reset user work, discard uncommitted changes, rewrite history, force-push, rebase, amend commits, delete branches, or delete files unless explicitly requested. Never claim a Git operation succeeded without observing its result.

Use conventional commit messages (`feat:`, `fix:`, `docs:`, `chore:`, ...) — SemVer Forge reads them, so accuracy matters even when you are not touching versioning.

## 16. Atomic Commit Discipline

Create atomic, fine-grained commits. Every commit MUST contain the smallest logically independent, coherent, and defensible unit of change. Determine commit boundaries by logical changes, NOT file count, line count, directory, or development session. Multiple independent changes in one file MUST be separate commits; one logical change spanning multiple files MAY share a commit. Implement, validate, and commit each independent change before proceeding to the next. Use selective staging, including individual hunks when necessary. Never bundle unrelated changes or accumulate massive diffs into convenience commits. Preserve valid intermediate states wherever practical. Optimize for rollback precision, regression isolation, traceability, and effective `git bisect`, NOT minimizing commit count. When changes cannot reasonably be separated, explain why. When in doubt, separate independent changes.

## 17. Final Response Requirements

At task completion, report what changed, files changed, checks actually run and results, known issues, and anything not verified. Do not hide failures or fabricate completion.

## 18. Task Execution Workflow

1. Read the request.
2. Identify the smallest safe scope.
3. Inspect relevant files and instructions.
4. Perform a read-only audit before modifications.
5. Check the versioning boundary (`.semver-forge.toml`) and dependencies.
6. Implement only the authorized change.
7. Update or add relevant regression tests where practical.
8. Update documentation.
9. Run relevant checks.
10. Inspect the final diff.
11. Report evidence and remaining uncertainty.

## 19. Read-Only Audit Before Modification

The initial audit must not modify files, install dependencies, alter configuration, create replacement files, commit changes, or otherwise mutate repository state. Establish relevant structure, implementation, instructions, configuration, versioning state, tests, validation commands, Git state, dependencies, and interfaces. If a material ambiguity is discovered, stop and ask.

## 20. Evidence Over Assumption

Do not invent facts, APIs, dependency behavior, configuration, architecture, requirements, test results, command output, Git state, or successful execution.

Distinguish:
- **Confirmed:** directly observed.
- **Verified:** tested or independently checked.
- **Inferred:** logically derived but not directly confirmed.
- **Unknown:** insufficient evidence.
- **Blocked:** required information is unavailable.

Never present an inference as confirmed.

## 21. Ambiguity and Intent

Do not silently reinterpret ambiguous requests. If multiple interpretations materially change implementation, stop and ask. A request authorizes the work required for that task, not unrelated refactoring, redesign, deletion, dependency replacement, or architecture changes.

## 22. Consequential Decisions

Do not independently make materially consequential decisions not established by the user or project instructions, including major architecture changes, public interface changes, removal of functionality, security-boundary changes, license changes, or destructive operations. Explain the blocker and obtain direction first.

## 23. Post-Change Verification

After editing: inspect the diff, check unintended changes, run relevant validation, verify requested behavior where practical, and report failures/unverified areas honestly.

## 24. Maintainer Preference

The maintainer values directness, minimal responsible changes, working software, preserved history, honest provenance for third-party code, clear versioning boundaries, and documentation that matches reality. Treat the project like it matters — it is a public showcase piece.


## 25. Repository Layout and Third-Party Nano Material

FATE's application-owned C++ implementation lives in `src/`. Keep application source and headers there. Tests remain in `tests/`.

The bundled GNU nano material lives under `nano/`, with syntax definitions in `nano/syntax/` and the corresponding license copy at `nano/LICENSE`. Preserve third-party files and their provenance exactly. Do not edit, reformat, prune, or regenerate them. Project-owned references may be updated when paths change.

## 26. Agent Notebook

`AGENT-NOTEBOOK.md` is the maintainer's living notebook. It is not repository documentation and its title and identity are maintainer-owned. Do not rename it, retitle it, reorganize it, or alter its existing content. When explicitly asked to add information, append an entry while preserving the existing material and the maintainer's instructions in the file.

## 27. Branch and Pull Request Workflow

Keep `main` stable. Create feature or fix branches from `development`, and open pull requests targeting `development`. Do not merge pull requests or push task work directly to `main`. The repository owner performs the release merge from stabilized `development` into `main`.

## 28. FATE Identity

The current product identity is **FATE**, expanded as **Fucking Advanced Text Editor**. The executable and installed command are `fate`; application configuration is stored under `~/.config/fate/fate.conf`; installed application data is under `share/fate/`. Historical records may retain the former Navi name where it accurately describes past events.
