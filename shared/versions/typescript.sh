typescript_dir=$PWD
typescript_project=
while :; do
  for typescript_config in "$typescript_dir"/tsconfig*.json; do
    [ ! -f "$typescript_config" ] || typescript_project=1
  done
  # Prefer the nearest installation, including a workspace root's compiler.
  if [ -x "$typescript_dir/node_modules/.bin/tsc" ]; then
    add '' "$(version "$typescript_dir/node_modules/.bin/tsc" --version)"
    typescript_project=
    break
  fi
  [ "$typescript_dir" = / ] && break
  typescript_dir=${typescript_dir%/*}
  [ -n "$typescript_dir" ] || typescript_dir=/
done
if [ -n "$typescript_project" ]; then
  add '' nover
fi
