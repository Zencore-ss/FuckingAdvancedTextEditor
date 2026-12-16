# navi roadmap

Living document for planned features. An entry here means the feature is
wanted and roughly understood - it is not scheduled and not promised.
Each project maintains a document like this one; when a request is real
but does not fit the current change set, it lands here instead of being
forgotten or half-built.

## Soft wrap

Display long lines across several screen rows without changing the
buffer (hard wrap via `hard_wrap` + `text_width` already exists and does
change the buffer). Soft wrap needs a visual-line model in the renderer:
cursor mapping, mouse click mapping, and vertical scrolling all become
two-dimensional. Deferred until it can be done without destabilizing the
current render path.

## Hotkey remapping

User-defined key bindings, configurable from the settings menu and the
config file. Needs a binding-table design first (which actions are
rebindable, how conflicts are reported, how vi-style two-key sequences
fit). Not started.

## External tools and plugins

Kate-inspired extensibility: run external commands against the buffer,
pipe the current line or a selection through a tool, and a small plugin
surface (likely scripts invoked with the buffer or a temp file as
input). Deliberately deferred: navi's value is being small, stable, and
unambiguous, and a plugin API freezes internals too early. Revisit once
the core feature set settles.

## Indentation tools in the settings menu

`:entab` / `:detab` / `:trim` are commands today. If a Tools section is
ever added to the settings menu, they belong there.
