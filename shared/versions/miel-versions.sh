#!/bin/sh
# Source checks in one shell and emit one plain-text entry per line.
versions_dir=${0%/*}

add() {
  display_version=$2
  case "$display_version" in
    v*) display_version=${display_version#v} ;;
    go*) display_version=${display_version#go} ;;
    Version[[:space:]]*|Python[[:space:]]*)
      display_version=${display_version#*[[:space:]]}
      display_version=${display_version#"${display_version%%[![:space:]]*}"}
      ;;
  esac
  printf '%s %s\n' "$1" "$display_version"
}

version() {
  version_output=$("$@" 2>/dev/null) || version_output=nover
  printf '%s' "${version_output:-nover}"
}

for check in node typescript go java python qml turbo yarn npm pnpm; do
  . "$versions_dir/$check.sh"
done
exit 0
