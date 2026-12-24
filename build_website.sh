#!/usr/bin/env bash
#
# Construit le site de présentation de Battalion 2004 (website/), avec le jeu dedans.
# Usage : ./build_website.sh [--spanish | --french] [--run] [--check] [--clean] [--help]

set -euo pipefail

usage() {
    cat <<'EOF'
Usage : ./build_website.sh [options]

Sans option, compile la version web du jeu, la met dans website/jeu/, puis
vérifie que tous les fichiers du site sont là. Les outils nécessaires sont
décrits dans INSTALL_WEB.md.

  --spanish    le jeu démarre en espagnol, au lieu de la langue du système
  --french     le jeu démarre en français, au lieu de la langue du système
  --run        sert ensuite le site sur http://127.0.0.1:8000/ (ou un autre
               port : PORT=8080)
  --check      vérifie seulement les fichiers du site, sans compiler ; avec
               --run, sert le site tel qu'il est
  --clean      supprime seulement website/jeu/, sans compiler
  -h, --help   affiche cette aide

La licence demande l'accord de l'auteur avant de mettre en ligne une version
modifiée du jeu : ce script ne publie rien.
EOF
}

run=0
build=1
clean_only=0
build_args=()
make_args=()

for arg in "$@"; do
    case "$arg" in
        --spanish) build_args=("$arg"); make_args=("LANGUAGEDEF=-DSPANISHLANG") ;;
        --french)  build_args=("$arg"); make_args=("LANGUAGEDEF=-DFRENCHLANG") ;;
        --run)     run=1 ;;
        --check)   build=0 ;;
        --clean)   clean_only=1 ;;
        -h|--help) usage; exit 0 ;;
        *)         echo "Option inconnue : $arg" >&2; usage >&2; exit 2 ;;
    esac
done

# les chemins sont relatifs à la racine du dépôt
cd "$(dirname "${BASH_SOURCE[0]}")"

if [ "$clean_only" -eq 1 ]; then
    rm -rf website/jeu
    echo "Supprimé : $PWD/website/jeu"
    exit 0
fi

if [ "$build" -eq 1 ]; then
    # buildBattalion.sh trouve Emscripten et dit ce qui manque ; make site n'a
    # ensuite plus qu'à copier, avec les mêmes options
    ./buildBattalion.sh --web "${build_args[@]}"
    rm -rf website/jeu
    make site "GL4ES=${GL4ES:-$HOME/battalion-web/gl4es}" "${make_args[@]}"
    echo
fi

# --- les fichiers du jeu, et ceux que la page demande
missing=0
need() {
    if [ ! -s "website/$1" ]; then
        echo "Fichier absent ou vide : website/$1" >&2
        missing=1
    fi
}
for f in index.html style.css site.js jeu/index.{html,js,wasm,data} jeu/sw.js jeu/manifest.webmanifest jeu/icon-{192,512}.png; do
    need "$f"
done
for f in battalion.data/music/*.wav; do
    need "jeu/music/$(basename "$f" .wav).mp3"
done
while read -r f; do
    need "$f"
done < <(grep -oE '(href|src)="[^"#]+' website/index.html | cut -d'"' -f2 | grep -vE '^[a-z]+:' | sort -u)

if [ "$missing" -ne 0 ]; then
    echo "Le site est incomplet : ./build_website.sh le construit en entier" >&2
    exit 1
fi
echo "Site complet : $PWD/website ($(du -sh website | cut -f1))"

if [ "$run" -eq 1 ]; then
    port="${PORT:-8000}"
    echo "Ouvrez http://127.0.0.1:$port/ (Ctrl+C arrête le serveur)"
    exec python3 -m http.server "$port" --bind 127.0.0.1 --directory website
fi
echo "Pour le voir : ./build_website.sh --check --run"
