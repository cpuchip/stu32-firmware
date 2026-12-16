#!/usr/bin/env bash
# A Rev A board's saved state, read, put back, or replaced by a test image (T395, abacus #24834; unit 112's boot test on
# a real board). Only board 0001 by default: the port must resolve to the /dev/serial/by-id link of the MAC in
# device/reva/port-id (REVA_PORT_ID overrides it, for another board with its owner's yes). Offsets and sizes are
# abstate's and abapps' in device/reva/partitions.csv. Everything runs in Espressif's pinned image; nothing is installed
# on the host.
#
#   device/reva/state.sh read  BYID OUT.bin          abstate and abapps (one span) read into OUT.bin, and its sha256
#   device/reva/state.sh write BYID IN.bin           that span written back (a read's file only: its size must match),
#                                                    verified, then a reset: the board boots on its own state again
#   device/reva/state.sh boot  BYID IMAGE            IMAGE (a core state image) alone into abstate, as the store saves
#                                                    it (build/store_img), abapps untouched, the chip left unreset: a
#                                                    script's `reset` then boots it and its load line says what loaded
#   device/reva/state.sh app   BYID PKG.bin          a package's single image (device/reva/package.sh's
#                                                    abacus_reva-<sha7>.bin) written at 0x0 as FLASH.md writes it;
#                                                    refused if it would reach abstate, so the saved state is kept
#   device/reva/state.sh talk  BYID SCRIPT LOG       device/standin/talk.py on the board, SCRIPT's lines, LOG kept
#
# BYID is /dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_<MAC>-if00; the S3's USB-Serial-JTAG comes back
# after a reset, so the container sees all of /dev (FLASH.md's lepton form).
set -euo pipefail
IMAGE="espressif/idf:v5.4.2"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OP="${1:?read, write, boot, app or talk}"
PORT="${2:?the board by its /dev/serial/by-id path}"
ID="${REVA_PORT_ID:-$(cat "$ROOT/device/reva/port-id")}"
want="$(readlink -f "$PORT")"
ok=0
for l in /dev/serial/by-id/*"$ID"*; do
    [ -e "$l" ] && [ "$(readlink -f "$l")" = "$want" ] && ok=1
done
[ "$ok" = 1 ] || { echo "state.sh: $PORT is not the board named in device/reva/port-id ($ID): nothing done" >&2; exit 2; }
part() { awk -F, -v n="$1" '$1 ~ "^"n {gsub(/ /, ""); print $4, $5}' "$ROOT/device/reva/partitions.csv"; }
read -r AOFF ASIZE <<<"$(part abstate)"
read -r POFF PSIZE <<<"$(part abapps)"
[ "$((AOFF + ASIZE))" = "$((POFF))" ] || { echo "state.sh: abapps does not follow abstate ($AOFF+$ASIZE, $POFF)" >&2; exit 2; }
SPAN=$((ASIZE + PSIZE))
in_idf() {
    docker run --rm -v "$ROOT:/w" -w /w -v /dev:/dev --device-cgroup-rule='c 166:* rmw' \
        --user "$(id -u):$(id -g)" --group-add "$(stat -L -c %g "$PORT")" -e HOME=/tmp "$IMAGE" \
        bash -c ". \"\$IDF_PATH/export.sh\" >/dev/null; $1"
}
rel() { realpath --relative-to="$ROOT" "$1"; }      # a path the container sees under /w
case "$OP" in
read)
    OUT="${3:?OUT.bin}"
    tmp="build/reva-state-read.bin"
    in_idf "esptool.py --chip esp32s3 -p \"\$(readlink -f $PORT)\" -b 460800 --before default_reset --after hard_reset read_flash $AOFF $SPAN $tmp"
    [ "$(stat -c %s "$ROOT/$tmp")" = "$SPAN" ] || { echo "state.sh: the read is not $SPAN bytes" >&2; exit 1; }
    mv "$ROOT/$tmp" "$OUT"
    echo "state.sh: read $AOFF + $SPAN bytes (abstate and abapps) into $OUT, sha256 $(sha256sum "$OUT" | cut -c1-64)"
    ;;
write)
    IN="${3:?IN.bin, a file state.sh read wrote}"
    [ "$(stat -c %s "$IN")" = "$SPAN" ] || { echo "state.sh: $IN is not a read's $SPAN bytes: nothing written" >&2; exit 2; }
    cp "$IN" "$ROOT/build/reva-state-write.bin"
    out="$(in_idf "esptool.py --chip esp32s3 -p \"\$(readlink -f $PORT)\" -b 460800 --before default_reset --after hard_reset write_flash $AOFF build/reva-state-write.bin" 2>&1)" || true
    echo "$out"
    case "$out" in *"Hash of data verified"*) ;; *) echo "state.sh: esptool did not write and verify it" >&2; exit 1 ;; esac
    echo "state.sh: $IN (sha256 $(sha256sum "$IN" | cut -c1-64)) written back at $AOFF, verified; the board reset"
    ;;
boot)
    IMG="${3:?a state image}"
    [ "$((ASIZE))" = $((0x80000)) ] || { echo "state.sh: abstate is not 0x80000 bytes: store_img writes that" >&2; exit 2; }
    make -s -C "$ROOT" build/store_img
    "$ROOT/build/store_img" "$IMG" "$ROOT/build/boot-state.bin"
    out="$(in_idf "esptool.py --chip esp32s3 -p \"\$(readlink -f $PORT)\" -b 460800 --before default_reset --after no_reset write_flash $AOFF build/boot-state.bin" 2>&1)" || true
    echo "$out"
    case "$out" in *"Hash of data verified"*) ;; *) echo "state.sh: esptool did not write and verify it" >&2; exit 1 ;; esac
    echo "state.sh: $IMG written to abstate at $AOFF (abapps untouched; the chip not reset)"
    ;;
app)
    PKG="${3:?a package image}"
    case "$(basename "$PKG")" in abacus_reva-[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f].bin) ;;
    *) echo "state.sh: $PKG is not a package's abacus_reva-<sha7>.bin: nothing written" >&2; exit 2 ;; esac
    [ "$(stat -c %s "$PKG")" -lt "$((AOFF))" ] || { echo "state.sh: $PKG would reach abstate: nothing written" >&2; exit 2; }
    out="$(in_idf "esptool.py --chip esp32s3 -p \"\$(readlink -f $PORT)\" -b 460800 --before default_reset --after hard_reset write_flash 0x0 $(rel "$PKG")" 2>&1)" || true
    echo "$out"
    case "$out" in *"Hash of data verified"*) ;; *) echo "state.sh: esptool did not write and verify it" >&2; exit 1 ;; esac
    echo "state.sh: $PKG written at 0x0, verified (abstate and abapps untouched); the board reset"
    ;;
talk)
    SCRIPT="${3:?SCRIPT}"
    LOG="${4:?LOG}"
    in_idf "python device/standin/talk.py $PORT $(rel "$LOG") $(rel "$SCRIPT")"
    ;;
*)
    echo "state.sh: read, write, boot, app or talk" >&2
    exit 2
    ;;
esac
