#!/usr/bin/env bash
#
# Compile le jeu avec le banc d'essai, puis joue les scénarios et vérifie leur
# résultat. Rien n'est écrit dans le dépôt ni dans le dossier personnel.
# Usage : tests/run.sh [--keep] [scénario...]

set -uo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
keep=0
names=()

for arg in "$@"; do
    case "$arg" in
        --keep) keep=1 ;;
        -h|--help)
            echo "Usage : tests/run.sh [--keep] [scénario...]"
            echo "  --keep   garde le dossier de travail (journaux et images)"
            exit 0 ;;
        *) names+=("$(basename "$arg" .txt)") ;;
    esac
done

if [ "${#names[@]}" -eq 0 ]; then
    # les plus longs d'abord, pour que tous finissent en même temps
    while read -r _ f; do names+=("$(basename "$f" .txt)"); done < <(
        for f in "$root"/tests/scenarios/*.txt; do
            echo "$(awk '$2 == "end" { print $1 }' "$f") $f"
        done | sort -rn)
fi

work="$(mktemp -d "${TMPDIR:-/tmp}/battalion-tests.XXXXXX")"
xvfb=
cleanup() {
    [ -z "$xvfb" ] || kill "$xvfb" 2>/dev/null
    if [ "$keep" -eq 1 ]; then echo "Dossier de travail : $work"; else rm -rf "$work"; fi
}
trap cleanup EXIT

# --- écran virtuel ; BATTALION_TEST_DISPLAY désigne un écran déjà lancé
if [ -n "${BATTALION_TEST_DISPLAY:-}" ]; then
    export DISPLAY="$BATTALION_TEST_DISPLAY"
elif command -v Xvfb >/dev/null; then
    Xvfb -displayfd 3 -screen 0 1280x800x24 3>"$work/display" >/dev/null 2>&1 &
    xvfb=$!
    for _ in $(seq 50); do [ -s "$work/display" ] && break; sleep 0.1; done
    export DISPLAY=":$(cat "$work/display")"
elif [ -n "${DISPLAY:-}" ]; then
    echo "Xvfb est introuvable (sudo apt install xvfb) : les fenêtres vont s'afficher."
else
    echo "Erreur : aucun écran, et Xvfb est introuvable (sudo apt install xvfb)" >&2
    exit 2
fi

# --- compilation, avec la détection des erreurs mémoire
jobs=$(( $(nproc) > 1 ? $(nproc) - 1 : 1 ))
wrap="-Wl,--wrap=glutSwapBuffers,--wrap=glutIdleFunc,--wrap=clock_gettime,--wrap=gameSrand,--wrap=doUpdate,--wrap=doDisplay"
build() {
    local dir="$work/$1"; shift
    mkdir -p "$dir/src"
    cp "$root/Makefile" "$dir"
    cp "$root"/src/*.c "$root"/src/*.h "$root"/tests/bench.c "$root"/tests/bench_extra.h "$root"/tests/bot.h "$dir/src"
    ( cd "$dir" && make -j"$jobs" EXTRAOBJ=src/bench.o LIBFLAGS="$wrap -fsanitize=address" \
        CC="${BATTALION_TEST_CC:-cc} -fsanitize=address -fno-omit-frame-pointer" "$@" ) >"$dir/build.log" 2>&1
    if [ ! -x "$dir/battalion" ] || grep -q 'warning:' "$dir/build.log"; then
        echo "ÉCHEC compilation $(basename "$dir")"
        grep -E 'error|warning|undefined' "$dir/build.log" | head -20
        touch "$work/failed"
    else
        echo "ok    compilation $(basename "$dir")"
    fi
}
build sound &
b1=$!
build silent AUDIOLIB= AUDIODEF= &
wait $b1 $!
[ ! -e "$work/failed" ] || exit 1

# --- scénarios, joués avec et sans le son
play() {
    local variant="$1" name="$2" dir="$work/$1-$2" status
    mkdir -p "$dir/home"
    local start=$SECONDS
    ln -s "$root/battalion.data" "$dir/battalion.data"
    (
        cd "$dir" || exit 1
        unset BATTALIONSCOREDIR BATTALIONDATADIR XDG_DATA_HOME XDG_CONFIG_HOME
        # un fichier <scénario>.d est copié dans le dossier personnel du jeu
        [ ! -d "$root/tests/scenarios/$name.d" ] || cp -r "$root/tests/scenarios/$name.d/." home/
        LC_ALL=C HOME="$dir/home" ALSOFT_DRIVERS=null ASAN_OPTIONS=detect_leaks=0 \
            BATTALIONDATE=20261222 \
            BENCH_SCENARIO="$root/tests/scenarios/$name.txt" \
            timeout 120 "$work/$variant/battalion"
    ) >"$dir/log" 2>&1
    status=$?
    if [ "$status" -eq 0 ] && grep -q '^PASSED' "$dir/log"; then
        echo "ok    $variant $name ($(grep '^PASSED' "$dir/log" | cut -d' ' -f2-), $((SECONDS - start)) s)"
        ! grep '^step' "$dir/log"
    else
        echo "ÉCHEC $variant $name (code $status)"
        grep -E '^FAIL|^step|ERROR: Add|^    #[0-6] ' "$dir/log" | head -20 | grep . || tail -5 "$dir/log"
        touch "$work/failed"
    fi
}
for name in "${names[@]}"; do
    for variant in sound silent; do
        while [ "$(jobs -rp | grep -vc "^${xvfb:-x}$")" -ge "$jobs" ]; do sleep 0.1; done
        play "$variant" "$name" &
        pids="${pids:-} $!"
    done
done
wait $pids

[ ! -e "$work/failed" ] || exit 1
echo "Tous les tests ont réussi."
