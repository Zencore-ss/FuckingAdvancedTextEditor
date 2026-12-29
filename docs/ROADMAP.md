# FATE roadmap

These features are accepted for future work. No release dates or implementation
order have been set.

- **Search and replace** — extend search so users can replace matched text.
- **Configurable keybindings** — allow remapping through settings and the
  configuration file. Define how conflicts and two-key Normal mode commands
  work before implementing the binding table.
- **External tools and plugins** — support running commands on buffer or
  selection text and provide a plugin interface. Defer the interface design
  until the core editor stabilizes.
- **Lazy loading for large files** — load file content on demand to reduce
  startup time and memory use.
- **Full Unicode editing** — support Unicode input, movement and deletion
  across grapheme clusters and account for terminal cell widths when drawing,
  wrapping and positioning the cursor.
- **Full nanorc compatibility** — expand directive, pattern and highlighting
  support to cover GNU nano syntax definitions.

## Recommendations for maintainer review (not approved work)

These are proposals from the December 29 documentation audit, not release
requirements or implementation authorization.

- **Selection and clipboard usability** — consider an optional explicitly
  invoked replace-selection operation (one undo step); preserve the current
  safe behavior where ordinary typing/paste does not delete the marked text.
  Evaluate an explicit cross-buffer clipboard separately from the existing
  per-buffer clipboard.
- **Find improvements** — as part of Search and replace, consider match count,
  case-sensitivity controls and an explicit current-buffer/marked-region scope.
  Define replace-one/replace-all preview and undo semantics before changes.
- **Consistent navigation keys** — evaluate allowing plain arrows, Home/End
  and PgUp/PgDn in Normal mode even without a mark while preserving existing
  vi-style keys; verify Termux key delivery and conflicts first.
- **Saved-state and scalable undo** — track the saved revision independently
  of undo/redo so returning to saved content can clear the modified marker.
  Consider bounded edit history for large files in conjunction with lazy loading.
- **Terminal accessibility** — maintain a compact, discoverable key reference
  when the on-screen keyboard reduces available dimensions, and verify
  modified keys, marked-region highlighting and menus on actual Termux.

