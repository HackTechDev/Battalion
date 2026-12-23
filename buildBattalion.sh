#!/usr/bin/env bash
#
# Compile Battalion 2004 : la version Linux et la version web, en même temps.
# Usage : ./buildBattalion.sh [--linux | --web] [--no-sound] [--spanish] [--french] [--run] [--clean] [--help]

set -euo pipefail

usage() {
    cat <<'EOF'
Usage : ./buildBattalion.sh [options]

Sans option, compile en même temps la version Linux (./battalion) et la version
pour le navigateur (web/). Si les outils de la version web ne sont pas installés
(voir INSTALL_WEB.md), seule la version Linux est compilée, avec un message.

  --linux      compile seulement la version Linux
  --web        compile seulement la version web
  --no-sound   version Linux sans le son (OpenAL/ALUT inutiles) ; la version
               web a toujours le son
  --spanish    démarre en espagnol, au lieu de la langue du système
  --french     démarre en français, au lieu de la langue du système
  --run        lance le jeu après la compilation ; avec --web, le sert sur
               http://127.0.0.1:8000/ (ou un autre port : PORT=8080)
  --clean      supprime les fichiers compilés, sans compiler : ceux des deux
               versions, ou d'une seule avec --linux ou --web
  -h, --help   affiche cette aide
EOF
}

sound=1
run=0
linux=1
web=1
clean_only=0
make_args=()

for arg in "$@"; do
    case "$arg" in
        --linux)    web=0 ;;
        --web)      linux=0 ;;
        --no-sound) sound=0; make_args+=("AUDIOLIB=" "AUDIODEF=") ;;
        --spanish)  make_args+=("LANGUAGEDEF=-DSPANISHLANG") ;;
        --french)   make_args+=("LANGUAGEDEF=-DFRENCHLANG") ;;
        --run)      run=1 ;;
        --clean)    clean_only=1 ;;
        -h|--help)  usage; exit 0 ;;
        *)          echo "Option inconnue : $arg" >&2; usage >&2; exit 2 ;;
    esac
done

if [ "$linux" -eq 0 ] && [ "$web" -eq 0 ]; then
    echo "Erreur : --linux et --web ne vont pas ensemble ; sans eux, les deux versions sont compilées" >&2
    exit 2
fi
if [ "$linux" -eq 0 ] && [ "$sound" -eq 0 ]; then
    echo "Erreur : la version web a toujours le son, --no-sound ne va pas avec --web" >&2
    exit 2
fi

# Le Makefile et les données du jeu sont relatifs à la racine du dépôt
cd "$(dirname "${BASH_SOURCE[0]}")"

if ! command -v make >/dev/null; then
    echo "Erreur : 'make' est introuvable (sudo apt install build-essential)" >&2
    exit 1
fi

if [ "$clean_only" -eq 1 ]; then
    if [ "$linux" -eq 1 ]; then
        make clean
        rm -f battalion
    fi
    [ "$web" -eq 0 ] || make webclean
    exit 0
fi

# --- version Linux : vérifie qu'un en-tête existe, sinon indique le paquet à installer
missing=()
need() {
    echo "#include <$1>" | cc -E -x c - >/dev/null 2>&1 || missing+=("$2")
}
if [ "$linux" -eq 1 ]; then
    if ! command -v cc >/dev/null; then
        echo "Erreur : 'cc' est introuvable (sudo apt install build-essential)" >&2
        exit 1
    fi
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
fi

# --- version web : Emscripten, gl4es et ffmpeg, installés selon INSTALL_WEB.md
emsdk="${EMSDK:-$HOME/battalion-web/emsdk}"
gl4es="${GL4ES:-$HOME/battalion-web/gl4es}"
web_problem=
if [ "$web" -eq 1 ]; then
    if ! command -v emcc >/dev/null && [ -f "$emsdk/emsdk_env.sh" ]; then
        set +u
        # shellcheck disable=SC1091
        source "$emsdk/emsdk_env.sh" >/dev/null 2>&1 || true
        set -u
    fi
    if ! command -v emcc >/dev/null; then
        web_problem="Emscripten (emcc) est introuvable dans $emsdk : voir INSTALL_WEB.md, étape 2"
    elif [ ! -f "$gl4es/lib/libGL.a" ]; then
        web_problem="$gl4es/lib/libGL.a est introuvable : voir INSTALL_WEB.md, étape 3"
    elif ! command -v ffmpeg >/dev/null; then
        web_problem="'ffmpeg' est introuvable (sudo apt install ffmpeg)"
    fi
    if [ -n "$web_problem" ]; then
        if [ "$linux" -eq 0 ]; then
            echo "Erreur : $web_problem" >&2
            exit 1
        fi
        web=0
    fi
fi

# --- les deux à la fois : un seul make partage les cœurs entre elles, et -k
# termine l'une quand l'autre échoue
targets=()
[ "$linux" -eq 0 ] || targets+=(battalion)
[ "$web" -eq 0 ] || targets+=(web)
make_args+=("GL4ES=$gl4es")
status=0
make -k -j"$(nproc)" "${targets[@]}" "${make_args[@]}" || status=$?

# built <cible> <nom> <fichier>
built() {
    # après un échec, un second passage dit laquelle est complète
    if [ "$status" -eq 0 ] || make "$1" "${make_args[@]}" >/dev/null 2>&1; then
        echo "Compilation réussie, version $2 : $PWD/$3"
    else
        echo "Échec de la compilation, version $2 (voir les erreurs plus haut)" >&2
    fi
}
echo
[ "$linux" -eq 0 ] || built battalion Linux battalion
[ "$web" -eq 0 ] || built web web web/index.html
[ -z "$web_problem" ] || echo "Version web non compilée : $web_problem" >&2
[ "$status" -eq 0 ] || exit "$status"

if [ "$run" -eq 1 ] && [ "$linux" -eq 1 ]; then
    exec ./battalion
elif [ "$run" -eq 1 ]; then
    # le navigateur refuse la page ouverte directement comme un fichier
    port="${PORT:-8000}"
    echo "Ouvrez http://127.0.0.1:$port/ (Ctrl+C arrête le serveur)"
    exec python3 -m http.server "$port" --bind 127.0.0.1 --directory web
elif [ "$web" -eq 1 ]; then
    echo "Pour jouer dans le navigateur : ./buildBattalion.sh --web --run"
fi
