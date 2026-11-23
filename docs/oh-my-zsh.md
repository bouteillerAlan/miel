# Oh My Zsh

Miel includes a native Oh My Zsh theme at `oh-my-zsh/themes/miel.zsh-theme`.
Version checks live in `shared/versions/`, with one sourceable script per tool.

## Features

- Honey-gold prompt based on the Miel palette.
- Root indicator, compact path, Git status, command status, and a second-line `λ` prompt marker.
- Git uses Nerd Font icons for branches (``), worktrees (`󰉍`), stashes (``), rebases (`󰑓`) and merges (`󰘬`).
- Compact paths keep the last two directories complete; earlier directories are reduced to their first letter.
- The `miel-versions` helper shows Node, TypeScript, Go, Java, Python, QML, Turbo, Yarn, npm, and pnpm versions when their project files are present.
- TypeScript uses the nearest `node_modules/.bin/tsc`, searching parent directories for workspace installations.
  This works from standalone repositories, monorepo roots, and nested packages or source directories.
  Projects with a `tsconfig*.json` but no installed compiler show `nover`; global TypeScript is not used.
- Version entries use the Miel red, orange, amber, and gold colors by position.

## Install

Install [Oh My Zsh](https://ohmyz.sh/) and use a Nerd Font so the Git and language icons render correctly.

The theme can be loaded directly from the shared Miel clone in `~/.zshrc`:

```sh
source ~/.config/miel/oh-my-zsh/themes/miel.zsh-theme
```

This does not require a symlink or `ZSH_THEME="miel"`. The theme resolves the bundled helper relative to its own file,
including when the theme is symlinked. It invokes the helper once per prompt; checks are sourced in that shell.
Only tools with matching project files are queried.

`MIEL_VERSIONS_COMMAND` can override the helper path with a shell script that prints one plain-text entry per line.
The theme adds spacing and colors; helpers do not emit prompt formatting.
The bundled helper can also run directly with `sh ~/.config/miel/shared/versions/miel-versions.sh`.

Alternatively, link the theme into Oh My Zsh's custom themes directory and set `ZSH_THEME="miel"`:

```sh
ln -s ~/.config/miel/oh-my-zsh/themes/miel.zsh-theme \
  "${ZSH_CUSTOM:-$ZSH/custom}/themes/miel.zsh-theme"
```

The theme also shows the duration of the last command in milliseconds at the end of the first prompt line.
