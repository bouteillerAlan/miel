if [ -f pnpm-lock.yaml ]; then
  add '' "$(version pnpm --version)"
fi
