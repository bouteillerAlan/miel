# gtklock

A terminal-style authentication panel over honey-gold Matrix rain, inspired by tuigreet.
Requires gtklock **4.0.x** and a compositor supporting `ext-session-lock-v1`.
GTK renders the interface; gtklock retains authentication and session locking.

## Build and launch

Build dependencies: a C compiler, Make, pkg-config, GTK 3, JSON-GLib, and GLib development files.
On Arch, the package names are `gcc`, `make`, `pkgconf`, `gtk3`, and `json-glib`.
The launcher also uses `flock` from util-linux and `pgrep` from procps-ng.

```sh
make -C ~/.config/miel/gtklock
~/.config/miel/gtklock/lock.sh
```

The second command locks the session. No root access or installation is needed to build the module.
Rebuild after changing `matrix.c`; the compiled module is intentionally ignored by Git.

The launcher supplies the layout, stylesheet, module, and shared palette path.
Concurrent launcher requests are serialized with a runtime lock file; an existing gtklock process is left alone.
If the module is absent or gtklock is not version 4.0.x, it uses the original static Miel stylesheet instead.
This fallback does not recover from a module crashing after locking; the compositor must keep the session locked.

## Configuration

Mango shortcut:

```ini
bind=SUPER,s,spawn,/home/a2n/.config/miel/gtklock/lock.sh
```

Use the same absolute launcher path in hypridle's `lock_cmd`, `before_sleep_cmd`, and idle `on-timeout`.
Replace `/home/a2n` for other users. Reload Mango and restart hypridle, or log out and back in, after editing them.
Do not start a second hypridle instance alongside an existing one.

The launcher is not a suspend-readiness handshake. Lock-before-suspend coordination still depends on
hypridle and the compositor; an existing process alone does not prove the session is locked.

## Theme sources

- `shared/palette.json`: shared colors, read directly by the animation module when the locker starts
- `cmd/build/main.go`: generates the existing `gtklock/style.css`; do not edit that generated file
- `gtklock/layout.css`: imports the generated stylesheet and adds terminal-style sizing and spacing
- `gtklock/layout.ui`: keeps gtklock's required widgets and authentication signals
- `gtklock/matrix.c`: per-output drawing area behind the form, with no input or authentication handling

The rain uses `cream` (`#FFF1CC`), `hot_gold` (`#FFC857`), and `dim_gold` (`#6F552C`), matching
`/etc/greetd/config.toml`. It uses katakana/ASCII glyphs, 6–18-frame trails, 0.30–1.10 rows per frame,
a 2% glyph mutation probability, and an approximately 30 FPS update limit.
The brightest glyph is kept visible before aging; this is not a frame-identical port of tuigreet.
Colors fall back to the values above if the palette is missing or invalid.

After editing shared colors, regenerate static themes with `go run ./cmd/build` from the repository root.
The animation reads the palette at the next launch and does not need rebuilding for color changes.

The panel shows time, date, the fixed session owner, password input, unlock action, and authentication status.
It deliberately omits session selection, user switching, and program-launching controls.
Font rendering and cell spacing differ from the Linux console; a monospace font with katakana coverage is recommended.
The module runs inside gtklock, so it is trusted code, not a sandboxed decoration.

## Non-locking preview and checks

```sh
cd ~/.config/miel/gtklock
make preview
MIEL_PALETTE=../shared/palette.json ./preview
```

This opens an ordinary window explicitly titled as a preview. Its password field and unlock button are disabled.
It never authenticates or requests a session lock.

`make test` checks animation state, resize, and palette loading/fallback without a display.
`make check` also loads the compiled module, validates its version exports and required layout widgets,
parses CSS, runs the animation, resizes the preview, and destroys it after 2.5 seconds.
Run under an isolated GTK Broadway display for unattended checks, or on your desktop for a short visible preview.
`G_DEBUG=fatal-warnings` makes GTK warnings fail the check.

Before relying on the design, manually test password failure/success, every monitor, hotplug, and suspend/resume.
A preview does not verify compositor isolation or PAM behavior.

## Upstream interface

`gtklock/vendor/window.h` is the unmodified header from gtklock v4.0.0, including its copyright notice.
`gtklock/layout.ui` adapts the upstream v4.0.0 layout. Both are covered by GPL-3.0; see the repository's `LICENSE`.

Sources:
- https://github.com/jovanlanik/gtklock/blob/v4.0.0/include/window.h
- https://github.com/jovanlanik/gtklock/blob/v4.0.0/res/gtklock.ui
- https://github.com/jovanlanik/gtklock/blob/v4.0.0/src/module.c

The module is pinned to the 4.0 ABI. Review upstream structure changes before supporting another minor version.
