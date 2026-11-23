if [ -f yarn.lock ]; then
  add '' "$(version yarn --version)"
fi
