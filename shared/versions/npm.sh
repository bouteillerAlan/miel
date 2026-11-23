if [ -f package-lock.json ]; then
  add '' "$(version npm --version)"
fi
