#!/usr/bin/env bash
#
# Essaie la version web (make web) dans un vrai navigateur : affichage, clavier,
# souris, son, sauvegardes, manette et plein écran.
# Usage : tests/web/run.sh [--install] [essai...]

set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../.." && pwd)"

if [ "${1:-}" = --install ]; then
    shift
    (cd "$here" && npm install --no-audit --no-fund && npx playwright install chromium-headless-shell)
fi
if [ -z "${NODE_PATH:-}" ] && [ ! -d "$here/node_modules/playwright" ]; then
    echo "Playwright est introuvable. Pour l'installer (environ 300 Mo) : tests/web/run.sh --install" >&2
    exit 2
fi
if [ ! -f "$root/web/index.html" ]; then
    echo "La version web n'est pas compilée : make web" >&2
    exit 2
fi
exec node "$here/web.js" "$root/web" "$@"
