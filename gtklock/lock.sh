#!/bin/sh
set -eu

theme=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
export MIEL_PALETTE="$theme/../shared/palette.json"

# Serialize simultaneous shortcut and idle requests for this graphical session.
if [ -n "${XDG_RUNTIME_DIR:-}" ]; then
    exec 9>"$XDG_RUNTIME_DIR/miel-gtklock.lock"
    flock -n 9 || exit 0
fi
pgrep -u "$(id -u)" -x gtklock >/dev/null && exit 0

# Keep locking available if the module is absent or gtklock's ABI changes.
case "$(gtklock --version)" in
    'gtklock v5.0.'*)
        if [ -r "$theme/matrix.so" ] && [ -r "$theme/layout.ui" ] && [ -r "$theme/layout.css" ]; then
            exec gtklock --style "$theme/layout.css" --layout "$theme/layout.ui" \
                --modules "$theme/matrix.so"
        fi
        ;;
esac
printf '%s\n' 'Miel: animation unavailable; using the standard gtklock layout.' >&2
exec gtklock --style "$theme/style.css"
