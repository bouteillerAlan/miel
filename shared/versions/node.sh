if [ -f package.json ]; then
  add '' "$(version node --version)"
fi
