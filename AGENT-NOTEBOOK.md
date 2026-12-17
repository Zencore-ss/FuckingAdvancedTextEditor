# Navi Agent Notebook

> Shared, version-controlled working notebook for human and LLM contributors.
> This file records discussions, observations, hypotheses, experiments, and context.
> **A notebook entry is not an approval, decision, requirement, or implementation authorization.**
> Do not silently promote discussion into a decision. Record an explicit decision separately
> only after the maintainer makes or confirms it.

## Entry format

Every new entry must include:

- **Machine timestamp:** ISO 8601 timestamp with UTC offset.
- **Human timestamp:** readable date, time, and timezone.
- **Subject:** the work area or topic.
- **Record type:** Discussion, Observation, Hypothesis, Experiment, or Decision Reference.
- **Context:** relevant background and current state.
- **Details:** what was said, observed, tested, or proposed.
- **Uncertainties:** what is not yet verified.
- **Divergence guardrails:** constraints later agents must preserve.
- **Model sign-off:** public model name/identifier, such as `GPT-6`, not an internal codename.

Append new entries. Do not rewrite historical entries to make later understanding look cleaner.
Correct errors by appending a clearly dated correction that references the original entry.
When a discussion later becomes a decision, preserve this discussion and create a separate,
explicit decision record with its own timestamp and sign-off.

---

## 2026-12-17 — Navi editor direction, syntax highlighting, and wrapping observations

- **Machine timestamp:** `2026-12-17T11:02:05-06:00`
- **Human timestamp:** December 17, 2026, 11:02 AM CST (UTC−06:00)
- **Subject:** Navi editor behavior, syntax subsystem, and product direction
- **Record type:** Discussion and user-reported observations; **NOT A DECISION**

### Context

The maintainer is investigating Navi's editor redraw behavior, settings menu, help panel,
syntax highlighting, user feedback, and discoverability. Two screenshots previously supplied
showed a settings dialog and a help panel whose content was clipped horizontally.

The intended editor identity is a deliberate hybrid of nano and vi, rather than a clone
or a project that leans so heavily toward either editor that it loses the strengths of the
other. The maintainer described the goal as putting the best parts of both approaches
together into a cohesive editor users would genuinely want to use.

The project's identity already describes this direction as:
- nano-like: insert-by-default/modeless editing, visible shortcut guidance, approachable
  save/exit and line operations;
- vi-like: an explicit Normal mode, modal navigation, motions, and command-line actions.

The maintainer's shorthand for the name and direction:
> “vi? Nah, nano? Nahno, Navi? Naviii!”

### Discussion and observations

1. **Syntax command behavior needs investigation.**
   - The maintainer tested `:syntax on|off` and observed that it reports whether syntax
     highlighting is enabled.
   - The maintainer also tested `:syntax sh` while a `sh.nanorc` file exists in the
     repository's syntax directory. Navi responded with an unknown-syntax message.
   - This suggests a mismatch somewhere among syntax-file discovery, nanorc parsing,
     syntax registry population, and manual syntax selection. The exact root cause is
     **not established by this discussion alone**.
   - The earlier assistant proposed a syntax path/discovery mismatch and parser limitations.
     Treat those as investigation leads, not verified root-cause conclusions. Re-audit the
     current source and runtime behavior before relying on them.
   - The maintainer wants syntax highlighting to become a real, dependable feature, not
     merely a toggle that appears to work.

2. **Hard wrapping was observed to work, but its interaction is surprising.**
   - The maintainer accidentally pressed `/` from the Termux extra-keys row.
   - The current line was cut/reflowed at the configured text-width limit.
   - The maintainer found this behavior useful and interesting.
   - This is a user-reported observation, not yet a complete specification of the key
     binding or wrapping implementation. Verify which key event was generated, what
     command/action handled it, and whether the operation modifies the document.
   - Do not confuse hard wrapping (changing document line structure) with soft wrapping
     (display-only visual continuation). Preserve this distinction in investigation,
     documentation, and any proposed UI explanation.

3. **Editor philosophy and balance.**
   - The maintainer does not want Navi to become simply “nano with a few vi keys” or
     “vi with a nano-like skin.”
   - The desired result is a thoughtful, coherent blend of the strongest practical
     characteristics of both: approachability and discoverability alongside modal
     efficiency and powerful navigation.
   - This is a product-direction discussion. It does not authorize a rewrite, wholesale
     redesign, or automatic adoption of every feature from either editor.
   - Evaluate features by whether they serve Navi's own cohesive interaction model.

4. **Prior interface concerns remain relevant context.**
   - Settings controls currently provide insufficient explanation and feedback.
   - Help/settings dialogs have been observed not to adapt correctly when the terminal
     is resized.
   - Help content can extend beyond the visible panel width, with no obvious way to
     inspect the clipped portion.
   - The editor needs discoverable guidance so users do not have to guess how to open
     help or understand controls.
   - These are discussion context and reported behavior; each implementation claim must
     be checked against current code and reproduced where possible.

### Divergence guardrails for future agents

- Treat this file as a discussion log, not a source of approved implementation decisions.
- Do not silently turn hypotheses into facts or proposals into requirements.
- Re-check current source before implementing or repeating a diagnosis. Code and runtime
  behavior may have changed since this entry.
- Do not assume `:syntax sh` fails because the file is absent; the maintainer specifically
  reports that `sh.nanorc` exists in the syntax directory.
- Investigate the full syntax path from discovery through parsing, registry, selection,
  matching, and terminal rendering. A successful toggle is not proof that highlighting
  works.
- Keep hard wrap and soft wrap conceptually and technically distinct.
- Do not silently change the semantics of existing settings or keybindings.
- Preserve the intended nano/vi balance. Do not privilege one editor's model by default.
- No broad rewrite, unrelated refactor, or redesign is authorized by this discussion.
- Follow repository workflow and instructions: keep `main` stable, use `development`
  for ongoing work, and use focused branches/PRs and granular commits for implementation.
- Keep third-party GNU nano syntax definitions' provenance and preservation constraints
  in `AGENTS.md` in force.

### Open investigation questions (not decisions)

- Why does `:syntax sh` report unknown when `syntax/sh.nanorc` exists?
- Which syntax directories are searched at runtime in development and installed builds?
- Which nanorc directives and regex constructs are actually supported?
- Are syntax definitions parsed successfully, registered, selected, and applied during
  rendering?
- What does the observed `/` key event invoke, and is the resulting hard-wrap operation
  intentional, documented, and consistent across terminals?
- How should Navi expose the strengths of nano and vi without inheriting either editor's
  awkwardness or confusing users?

### Model sign-off

- **Model:** GPT-6
- **Sign-off scope:** This entry records the discussion and observations above. It does not
  approve implementation decisions or claim that the open technical questions are resolved.
