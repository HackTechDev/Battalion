#!/usr/bin/env bash
#
# Mesure l'équilibre des quatorze monstres : un joueur simulé (bot.h) joue la même
# campagne avec chacun, plusieurs fois, et un tableau donne les moyennes.
# Usage : tests/balance.sh [parties par monstre] [durée maximale, en secondes de jeu] [première graine]

set -uo pipefail

games="${1:-12}"
limit="${2:-600}"
first="${3:-1}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
work="$(mktemp -d "${TMPDIR:-/tmp}/battalion-balance.XXXXXX")"
xvfb=
cleanup() { [ -z "$xvfb" ] || kill "$xvfb" 2>/dev/null; rm -rf "$work"; }
trap cleanup EXIT

if [ -n "${BATTALION_TEST_DISPLAY:-}" ]; then
    export DISPLAY="$BATTALION_TEST_DISPLAY"
elif command -v Xvfb >/dev/null; then
    Xvfb -displayfd 3 -screen 0 1280x800x24 3>"$work/display" >/dev/null 2>&1 &
    xvfb=$!
    for _ in $(seq 50); do [ -s "$work/display" ] && break; sleep 0.1; done
    export DISPLAY=":$(cat "$work/display")"
else
    echo "Erreur : Xvfb est introuvable (sudo apt install xvfb)" >&2
    exit 2
fi

jobs=$(( $(nproc) > 1 ? $(nproc) - 1 : 1 ))
mkdir "$work/src"
cp "$root/Makefile" "$work"
cp "$root"/src/*.c "$root"/src/*.h "$root"/tests/bench.c "$root"/tests/*.h "$work/src"
wrap="-Wl,--wrap=glutSwapBuffers,--wrap=glutIdleFunc,--wrap=clock_gettime,--wrap=gameSrand,--wrap=doUpdate,--wrap=doDisplay"
make -C "$work" -j"$jobs" AUDIOLIB= AUDIODEF= EXTRAOBJ=src/bench.o LIBFLAGS="$wrap" \
    CC="${BATTALION_TEST_CC:-cc} -O2" >"$work/build.log" 2>&1 || { tail -5 "$work/build.log"; exit 1; }

# play <touche du monstre> <graine>
play() {
    local dir="$work/$1-$2"
    mkdir -p "$dir/home"
    ln -s "$root/battalion.data" "$dir/battalion.data"
    printf '1 window 100 80\n1 speed 5\n2 press space\n3 press %s\n4 bot 1\n%d end\n' "$1" $((limit * 25)) >"$dir/scenario"
    ( cd "$dir" && unset BATTALIONSCOREDIR BATTALIONDATADIR XDG_DATA_HOME XDG_CONFIG_HOME
      LC_ALL=C HOME="$dir/home" BENCH_SEED="$2" BENCH_SCENARIO="$dir/scenario" \
          timeout 120 "$work/battalion" >log 2>&1 )
    grep '^BOT' "$dir/log" || echo "Partie perdue : monstre $1, graine $2" >&2
}

pids=
for seed in $(seq "$first" $((first + games - 1))); do
    for key in 6 8 7 9 0 5 4 3 k h g l j n; do
        while [ "$(jobs -rp | grep -vc "^${xvfb:-x}$")" -ge "$jobs" ]; do sleep 0.05; done
        play "$key" "$seed" >"$work/result-$key-$seed" &
        pids="$pids $!"
    done
done
wait $pids

cat "$work"/result-* | awk '
    { n[$2]++; score[$2] += $3; square[$2] += $3 * $3; build[$2] += $4; city[$2] += $5; time[$2] += $6; dead[$2] += $7 }
    END {
	split("Googelon Vapeur Techs Flutter Mekagon Arachna Vermis Florax Kraken Hydrax Kongar Morphax Medusar Granitor", name, " ")
	printf "%-9s %7s %7s %7s %9s %7s %8s %7s\n", "monstre", "parties", "points", "+/-", "immeubles", "villes", "secondes", "morts"
	for (m = 0; m < 14; m++)
	    if (n[m])
		printf "%-9s %7d %7d %7d %9.1f %7.2f %8d %6d%%\n", name[m + 1], n[m], score[m] / n[m],
		    sqrt((square[m] / n[m] - (score[m] / n[m]) ^ 2) / n[m]), build[m] / n[m], city[m] / n[m], time[m] / n[m], 100 * dead[m] / n[m]
    }'
