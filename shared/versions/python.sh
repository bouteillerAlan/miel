if [ -f pyproject.toml ] || [ -f requirements.txt ] || [ -f Pipfile ] || [ -f setup.py ]; then
  if command -v python3 >/dev/null 2>&1; then
    add '' "$(version python3 --version)"
  else
    add '' "$(version python --version)"
  fi
fi
