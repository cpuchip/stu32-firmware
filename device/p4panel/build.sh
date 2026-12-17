#!/usr/bin/env bash
# Builds the 10.1 inch panel's firmware (T404) in Espressif's pinned image: the games and Casimir as the other boards,
# the Intel library cross-built for the P4, then idf.py. Nothing is flashed here.
set -euo pipefail
IMAGE="espressif/idf:v5.4.2"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
# P4PANEL_PANEL_TIMING=1: the flicker test build with the panel's own timing (T404), in its own build folder
if [ "${P4PANEL_PANEL_TIMING:-0}" = 1 ]; then B=build-paneltiming; T=ON; else B=build; T=OFF; fi
# a changed sdkconfig.defaults takes effect: ESP-IDF never re-reads it into an existing sdkconfig (unit 051)
if [ "$ROOT/device/p4panel/sdkconfig.defaults" -nt "$ROOT/device/p4panel/$B/sdkconfig" ]; then
    rm -f "$ROOT/device/p4panel/$B/sdkconfig"
fi
python3 "$ROOT/scripts/gen_games.py" "$ROOT/games.list" "$ROOT/build/games"
"$ROOT/scripts/fetch-casim.sh"
docker run --rm -v "$ROOT:/project" -w /project --user "$(id -u):$(id -g)" -e HOME=/tmp \
    -e AB_CORE_COMMIT_HOST="$(sh "$ROOT/scripts/host-commit.sh" "$ROOT")" -e B="$B" -e T="$T" "$IMAGE" bash -c '
set -euo pipefail
. "$IDF_PATH/export.sh" >/dev/null
TARGET=esp32p4 scripts/fetch-intel-dfp.sh
cd device/p4panel
idf.py -B "$B" -DSDKCONFIG="$B/sdkconfig" -DP4PANEL_PANEL_TIMING="$T" build
'
