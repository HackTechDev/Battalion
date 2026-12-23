#!/usr/bin/env bash
#
# Compile Battalion 2004.
# Usage : ./buildBattalion.sh [--web] [--no-sound] [--spanish] [--french] [--run] [--clean] [--help]

set -euo pipefail

usage() {
    cat <<'EOF'
Usage : ./buildBattalion.sh [options]

  --web        compile la version pour le navigateur, dans web/ (voir INSTALL_WEB.md)
  --no-sound   compile sans le son (OpenAL/ALUT inutiles)
  --spanish    démarre en espagnol, au lieu de la langue du système
  --french     démarre en français, au lieu de la langue du système
  --run        lance le jeu après la compilation ; avec --web, le sert sur
               http://127.0.0.1:8000/ (ou un autre port : PORT=8080)
  --clean      supprime les fichiers compilés, sans compiler ; avec --web, web/
  -h, --help   affiche cette aide
EOF
}

sound=1
run=0
web=0
clean_only=0
make_args=()

for arg in "$@"; do
    case "$arg" in
        --web)      web=1 ;;
        --no-sound) sound=0; make_args+=("AUDIOLIB=" "AUDIODEF=") ;;
        --spanish)  make_args+=("LANGUAGEDEF=-DSPANISHLANG") ;;
        --french)   make_args+=("LANGUAGEDEF=-DFRENCHLANG") ;;
        --run)      run=1 ;;
        --clean)    clean_only=1 ;;
        -h|--help)  usage; exit 0 ;;
        *)          echo "Option inconnue : $arg" >&2; usage >&2; exit 2 ;;
    esac
done

if [ "$web" -eq 1 ] && [ "$sound" -eq 0 ]; then
    echo "Erreur : la version web a toujours le son, --no-sound ne va pas avec --web" >&2
    exit 2
fi

# Le Makefile et les données du jeu sont relatifs à la racine du dépôt
cd "$(dirname "${BASH_SOURCE[0]}")"

# --- version web : Emscripten, gl4es et ffmpeg, installés selon INSTALL_WEB.md
build_web() {
    local emsdk="${EMSDK:-$HOME/battalion-web/emsdk}" gl4es="${GL4ES:-$HOME/battalion-web/gl4es}" port="${PORT:-8000}"

    if ! command -v make >/dev/null; then
        echo "Erreur : 'make' est introuvable (sudo apt install build-essential)" >&2
        exit 1
    fi
    if [ "$clean_only" -eq 1 ]; then
        make webclean
        exit 0
    fi
    if ! command -v emcc >/dev/null && [ -f "$emsdk/emsdk_env.sh" ]; then
        # shellcheck disable=SC1091
        set +u
        source "$emsdk/emsdk_env.sh" >/dev/null 2>&1 || true
        set -u
    fi
    if ! command -v emcc >/dev/null; then
        echo "Erreur : Emscripten (emcc) est introuvable dans $emsdk : voir INSTALL_WEB.md, étape 2" >&2
        exit 1
    fi
    if [ ! -f "$gl4es/lib/libGL.a" ]; then
        echo "Erreur : $gl4es/lib/libGL.a est introuvable : voir INSTALL_WEB.md, étape 3" >&2
        exit 1
    fi
    if ! command -v ffmpeg >/dev/null; then
        echo "Erreur : 'ffmpeg' est introuvable (sudo apt install ffmpeg)" >&2
        exit 1
    fi

    make -j"$(nproc)" web GL4ES="$gl4es" "${make_args[@]}"
    echo
    echo "Compilation réussie : $PWD/web/index.html"

    # le navigateur refuse la page ouverte directement comme un fichier
    if [ "$run" -eq 1 ]; then
        echo "Ouvrez http://127.0.0.1:$port/ (Ctrl+C arrête le serveur)"
        exec python3 -m http.server "$port" --bind 127.0.0.1 --directory web
    fi
    echo "Pour y jouer : ./buildBattalion.sh --web --run"
    exit 0
}

if [ "$web" -eq 1 ]; then
    build_web
fi

for tool in make cc; do
    if ! command -v "$tool" >/dev/null; then
        echo "Erreur : '$tool' est introuvable (sudo apt install build-essential)" >&2
        exit 1
    fi
done

if [ "$clean_only" -eq 1 ]; then
    make clean
    rm -f battalion
    exit 0
fi

# Vérifie qu'un en-tête existe, sinon indique le paquet à installer
missing=()
need() {
    echo "#include <$1>" | cc -E -x c - >/dev/null 2>&1 || missing+=("$2")
}
need GL/glu.h  libglu1-mesa-dev
need GL/glut.h freeglut3-dev
need X11/Xlib.h libx11-dev
if [ "$sound" -eq 1 ]; then
    need AL/al.h   libopenal-dev
    need AL/alut.h libalut-dev
fi
if [ "${#missing[@]}" -gt 0 ]; then
    echo "Erreur : bibliothèques manquantes. Pour les installer :" >&2
    echo "  sudo apt install ${missing[*]}" >&2
    exit 1
fi

make -j"$(nproc)" "${make_args[@]}"

echo
echo "Compilation réussie : $PWD/battalion"

if [ "$run" -eq 1 ]; then
    exec ./battalion
fi
