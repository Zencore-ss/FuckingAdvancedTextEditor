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
