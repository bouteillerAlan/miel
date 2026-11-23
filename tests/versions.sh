#!/bin/sh
# Exercise version checks without invoking installed runtimes.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
fixture=$(mktemp -d)
trap 'rm -rf "$fixture"' EXIT HUP INT TERM
mkdir -p "$fixture/bin" "$fixture/project/packages/app" "$fixture/empty"
helper=$root/shared/versions/miel-versions.sh

cat > "$fixture/bin/tool" <<'EOF'
#!/bin/sh
printf '%s\n' "${0##*/}" >> "$CALL_LOG"
case ${0##*/} in
  node) printf 'v22.1.0\n' ;;
  tsc) printf 'Version 5.8.0\n' ;;
  go) printf 'go version go1.24.0 linux/amd64\n' ;;
  java) printf 'openjdk version "21.0.1"\n' >&2 ;;
  python3) printf 'Python 3.13.0\n' ;;
  qml) printf 'qml 6.8.0\n' ;;
  turbo) printf '2.5.0\n' ;;
  yarn) printf '4.0.0\n' ;;
  npm) printf '10.0.0\n' ;;
  pnpm) printf '9.0.0\n' ;;
esac
EOF
chmod +x "$fixture/bin/tool"
for tool in node tsc go java python3 qml turbo yarn npm pnpm; do
  ln -s tool "$fixture/bin/$tool"
done
export PATH="$fixture/bin:$PATH" CALL_LOG="$fixture/calls"
cd "$fixture/empty"
[ -z "$(sh "$helper")" ]
[ ! -e "$CALL_LOG" ]

cd "$fixture/project"
mkdir -p node_modules/.bin
ln -s "$fixture/bin/tool" node_modules/.bin/tsc
touch package.json tsconfig.json go.mod pom.xml pyproject.toml a.qml b.qml turbo.json
touch yarn.lock package-lock.json pnpm-lock.yaml
expected=' 22.1.0
 5.8.0
 1.24.0
 21.0.1
 3.13.0
QML 6.8.0
 2.5.0
 4.0.0
 10.0.0
 9.0.0'
[ "$(sh "$helper")" = "$expected" ]
[ "$(wc -l < "$CALL_LOG")" -eq 10 ]
[ "$(sort -u "$CALL_LOG" | wc -l)" -eq 10 ]

cd packages/app
touch package.json
[ "$(sh "$helper")" = ' 22.1.0
 5.8.0
 2.5.0' ]

# A package-local compiler takes precedence over the workspace compiler.
mkdir -p node_modules/.bin src
printf '#!/bin/sh\nprintf "Version 6.0.0\\n"\n' > node_modules/.bin/tsc
chmod +x node_modules/.bin/tsc
cd src
[ "$(sh "$helper")" = ' 6.0.0
 2.5.0' ]

# A global compiler must not stand in for missing project dependencies.
mkdir "$fixture/uninstalled"
cd "$fixture/uninstalled"
touch tsconfig.app.json
[ "$(sh "$helper")" = ' nover' ]

cd "$fixture/empty"
touch go.mod
mkdir "$fixture/missing"
[ "$(PATH="$fixture/missing" /bin/sh "$helper")" = ' nover' ]

if command -v zsh >/dev/null 2>&1; then
  ln -s "$root/oh-my-zsh/themes/miel.zsh-theme" "$fixture/theme.zsh"
  cat > "$fixture/custom.sh" <<'EOF'
printf 'call\n' >> "$CALL_LOG"
printf 'Node 22\nGo 1.24\n'
EOF
  export TEST_THEME="$fixture/theme.zsh" TEST_HELPER="$helper" TEST_CUSTOM="$fixture/custom.sh"
  zsh -f -c '
    source "$TEST_THEME"
    [[ $MIEL_VERSIONS_COMMAND == $TEST_HELPER ]] || exit 1
    MIEL_VERSIONS_COMMAND=$TEST_CUSTOM
    : > "$CALL_LOG"
    output=$(_miel_versions)
    [[ $output == "%F{#d70000}Node 22%f"$'"'"'\u2060 '"'"'"%F{#ff5f00}Go 1.24%f" ]] || exit 1
    [[ $(< "$CALL_LOG") == call ]] || exit 1
  '
fi
printf 'Version checks passed\n'
