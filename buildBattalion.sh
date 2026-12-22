#!/usr/bin/env bash
#
# Compile Battalion 2004.
# Usage : ./buildBattalion.sh [--no-sound] [--spanish] [--french] [--run] [--clean] [--help]

set -euo pipefail

usage() {
    cat <<'EOF'
Usage : ./buildBattalion.sh [options]

  --no-sound   compile sans le son (OpenAL/ALUT inutiles)
  --spanish    démarre en espagnol, au lieu de la langue du système
  --french     démarre en français, au lieu de la langue du système
  --run        lance le jeu après la compilation
  --clean      supprime les fichiers compilés, sans compiler
  -h, --help   affiche cette aide
EOF
}

sound=1
run=0
clean_only=0
make_args=()

for arg in "$@"; do
    case "$arg" in
        --no-sound) sound=0; make_args+=("AUDIOLIB=" "AUDIODEF=") ;;
        --spanish)  make_args+=("LANGUAGEDEF=-DSPANISHLANG") ;;
        --french)   make_args+=("LANGUAGEDEF=-DFRENCHLANG") ;;
        --run)      run=1 ;;
        --clean)    clean_only=1 ;;
        -h|--help)  usage; exit 0 ;;
        *)          echo "Option inconnue : $arg" >&2; usage >&2; exit 2 ;;
    esac
done

# Le Makefile et les données du jeu sont relatifs à la racine du dépôt
cd "$(dirname "${BASH_SOURCE[0]}")"

for tool in make cc; do
    if ! command -v "$tool" >/dev/null; then
        echo "Erreur : '$tool' est introuvable (sudo apt install build-essential)" >&2
        exit 1
    fi
done

# Toujours repartir de zéro : le Makefile ne suit ni les .h ni les options
make clean
rm -f battalion

if [ "$clean_only" -eq 1 ]; then
    exit 0
fi

# Vérifie qu'un en-tête existe, sinon indique le paquet à installer
missing=()
need() {
    echo "#include <$1>" | cc -E -x c - >/dev/null 2>&1 || missing+=("$2")
}
need GL/glu.h  libglu1-mesa-dev
need GL/glut.h freeglut3-dev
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
