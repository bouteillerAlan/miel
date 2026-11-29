# gtklock

A terminal-style authentication panel over seasonal falling flakes, matching the Neovim dashboard.
Requires gtklock **5.0.x** and a compositor supporting `ext-session-lock-v1`.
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
If the module is absent or gtklock is not version 5.0.x, it uses the original static Miel stylesheet instead.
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

- `shared/palette.json`: shared colors for the static authentication panel
- `cmd/build/main.go`: generates the existing `gtklock/style.css`; do not edit that generated file
- `gtklock/layout.css`: imports the generated stylesheet and adds terminal-style sizing and spacing
- `gtklock/layout.ui`: keeps gtklock's required widgets and authentication signals
- `gtklock/matrix.c`: per-output drawing area behind the form, with no input or authentication handling

The animation uses the dashboard's four-color palettes, seasonal greetings, and sparse emoji among `#` flakes.
Flakes update every 150 ms, settle at the bottom, and flash and clear full rows; counters show cleared rows
and generated flakes. Each output has independent animation state, reset on resize.
Defaults are Christmas in December/January, St. Patrick's in March, Easter in April, Halloween in October,
and retro otherwise. Override at launch with `MIEL_SEASON=retro|xmas|st_patricks|easter|halloween`.
Unknown values use the calendar default. No palette-cycling key is registered, so password input is unchanged.
The greeting cycles colors; the existing authentication panel stays above the animation.

After editing shared colors, regenerate static themes with `go run ./cmd/build` from the repository root.
Seasonal animation colors live in `gtklock/matrix.c` and require rebuilding after changes.

The panel shows time, date, the fixed session owner, password input, unlock action, and authentication status.
It deliberately omits session selection, user switching, and program-launching controls.
A monospace font and an emoji fallback font are recommended.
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

The module targets the 5.0 ABI, including 5.0.x patch releases. The window fields used by the module and
its creation callback were checked against the installed gtklock 5.0.0 binary; their layout matches the
vendored header. Review ABI changes before supporting another major or minor version.
