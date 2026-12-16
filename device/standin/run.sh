#!/usr/bin/env bash
# Builds and flashes the stand-in in Espressif's pinned image, then talks to it over its console.
#
#   device/standin/run.sh /dev/ttyACM0                 build, flash, then a session (stdin keys)
#   device/standin/run.sh /dev/ttyACM0 script.txt      build, flash, run the script's lines
#   FLASH=0 device/standin/run.sh /dev/ttyACM0 s.txt   no build or flash: talk to what is there
#   STU_WASM=1 device/standin/run.sh ...                with WAMR (decisions 67, 68), in build-wasm
#   GAMES_LIST=games-wasm-gate.list ...                  another games list (the wasm gate's), default games.list
#   BOOT_IMAGE=tests/golden-v28-0110-staleline.img ...   (unit 112) before the talk, that state image written alone into
#                                                        the abstate partition, the chip left unreset: the script's
#                                                        own `reset` then boots it, and the boot's load line shows
#                                                        whether the image loaded or MEMORY CLEAR followed
#
# The session's transcript is kept in build/standin.log. Nothing is installed on the host.
set -euo pipefail
PORT="${1:?serial port}"
SCRIPT="${2:-}"
IMAGE="espressif/idf:v5.4.2"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WASM="${STU_WASM:-0}"
B=build
[ "$WASM" = 1 ] && B=build-wasm
LIST="$ROOT/${GAMES_LIST:-games.list}"
mkdir -p "$ROOT/build"
# a changed sdkconfig.defaults takes effect: ESP-IDF never re-reads it into an existing sdkconfig, so that one is made
# again (unit 051: QIO set in the defaults stayed DIO in an old build)
if [ "${FLASH:-1}" = 1 ] && { [ "$ROOT/device/standin/sdkconfig.defaults" -nt "$ROOT/device/standin/$B/sdkconfig" ] ||
    { [ "$WASM" = 1 ] && [ "$ROOT/device/sdkconfig.wasm" -nt "$ROOT/device/standin/$B/sdkconfig" ]; }; }; then
    rm -f "$ROOT/device/standin/$B/sdkconfig"
fi
[ "${FLASH:-1}" = 1 ] && python3 "$ROOT/scripts/gen_games.py" "$LIST" "$ROOT/build/games"
[ "${FLASH:-1}" = 1 ] && "$ROOT/scripts/fetch-casim.sh"
[ "${FLASH:-1}" = 1 ] && [ "$WASM" = 1 ] && "$ROOT/scripts/fetch-wamr.sh"
# the container's environment, the same for the flash and the talk
# Unit 112 (abacus #24821): BOOT_IMAGE writes the state partition and nothing else, and only to the stand-in. The port
# must resolve to a /dev/serial/by-id link named by device/standin/port-id (this bench's stand-in; STANDIN_PORT_ID
# overrides it for another bench), so another board on the box (casim's, Rev A) is never written. The offset and size
# are abstate's in device/standin/partitions.csv; the partition image is build/store_img's (tests/store_img.c).
if [ -n "${BOOT_IMAGE:-}" ]; then
    ID="${STANDIN_PORT_ID:-$(cat "$ROOT/device/standin/port-id")}"
    want="$(readlink -f "$PORT")"
    ok=0
    for l in /dev/serial/by-id/*"$ID"*; do
        [ -e "$l" ] && [ "$(readlink -f "$l")" = "$want" ] && ok=1
    done
    [ "$ok" = 1 ] || { echo "run.sh: BOOT_IMAGE: $PORT is not the stand-in's port ($ID): nothing written" >&2; exit 2; }
    PART="$(awk -F, '$1 ~ /^abstate/ {gsub(/ /, ""); print $4, $5}' "$ROOT/device/standin/partitions.csv")"
    OFF="${PART% *}"
    [ "${PART#* }" = 0x80000 ] || { echo "run.sh: BOOT_IMAGE: abstate is not 0x80000 bytes ($PART): store_img writes that" >&2; exit 2; }
    make -s -C "$ROOT" build/store_img
    "$ROOT/build/store_img" "$BOOT_IMAGE" "$ROOT/build/boot-state.bin"
fi
run_in() {
    local dev; dev=$(readlink -f "$PORT")
    docker run --rm -i -v "$ROOT:/project" -w /project \
        --user "$(id -u):$(id -g)" --group-add "$(stat -c %g "$dev")" --device "$dev" \
        -e HOME=/tmp -e AB_CORE_COMMIT_HOST="$(sh "$ROOT/scripts/host-commit.sh" "$ROOT")" -e PORT="$dev" -e SCRIPT="$SCRIPT" \
        -e STU_WASM="$WASM" -e B="$B" "$IMAGE" bash -c "set -euo pipefail; . \"\$IDF_PATH/export.sh\" >/dev/null; $1"
}
if [ "${FLASH:-1}" = 1 ]; then
    run_in 'TARGET=esp32s3 scripts/fetch-intel-dfp.sh
        cd device/standin
        idf.py -B "$B" -DSDKCONFIG="$B/sdkconfig" build
        idf.py -B "$B" -DSDKCONFIG="$B/sdkconfig" -p "$PORT" flash'
    # The port after a flash (abacus #17527): esptool's reset re-enumerates the board's USB serial during its first boot,
    # and a container holds only the device node it started with, so talking from the flash's container lost the console
    # at every flash (units 087, 096, 100, 103). Talk from a new container once the by-id link is back: 3 s (as
    # scripts/resources.py's board path waits), then up to 10 s for the link to name a character device. Not opened here:
    # an open of a cdc-acm port raises DTR and RTS.
    sleep 3
    for _ in $(seq 1 20); do
        [ -c "$(readlink -f "$PORT")" ] && break
        sleep 0.5
    done
    [ -c "$(readlink -f "$PORT")" ] || { echo "run.sh: $PORT did not come back after the flash" >&2; exit 1; }
fi
if [ -n "${BOOT_IMAGE:-}" ]; then
    out="$(run_in "esptool.py --chip esp32s3 -p \"\$PORT\" --after no_reset write_flash $OFF build/boot-state.bin" 2>&1)" || true
    echo "$out"
    case "$out" in
    *"Hash of data verified"*) echo "run.sh: BOOT_IMAGE: $BOOT_IMAGE written to abstate at $OFF (the chip not reset)" ;;
    *) echo "run.sh: BOOT_IMAGE: esptool did not write and verify it" >&2; exit 1 ;;
    esac
fi
run_in 'python device/standin/talk.py "$PORT" /project/build/standin.log ${SCRIPT:+"/project/$SCRIPT"}'
