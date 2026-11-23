turbo_root=$PWD
while :; do
  if [ -f "$turbo_root/package.json" ] &&
    { [ -f "$turbo_root/turbo.json" ] || [ -f "$turbo_root/turbo.jsonc" ]; }; then
    turbo_output=
    if [ -x "$turbo_root/node_modules/.bin/turbo" ]; then
      turbo_output=$(version "$turbo_root/node_modules/.bin/turbo" --version)
    elif command -v turbo >/dev/null 2>&1; then
      turbo_output=$(version turbo --version)
    elif command -v node >/dev/null 2>&1; then
      turbo_output=$(node -e '
        const p = require(process.argv[1]);
        console.log((p.devDependencies || {}).turbo || (p.dependencies || {}).turbo || "");
      ' "$turbo_root/package.json" 2>/dev/null)
    fi
    turbo_output=${turbo_output%%'
'*}
    add '' "${turbo_output:-nover}"
    break
  fi
  [ "$turbo_root" = / ] && break
  turbo_root=${turbo_root%/*}
  [ -n "$turbo_root" ] || turbo_root=/
done
