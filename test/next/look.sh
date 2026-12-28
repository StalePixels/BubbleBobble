#!/bin/sh
# look.sh NAME SECONDS "KEYS" "SNAP TIMES" [debug]: runs the game on the Next in
# Pinesy, from the SD card. KEYS and the log are as look.lua says. It prints the
# folder with the log and the pictures. With BUBBLE_NET=1 the original is not on
# the card, so the game downloads it, at real speed. BUBBLE_HZ=60: 60 frames.
: "${PINESY_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for copies of the SD card}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
build=$root/build/${5:-release}; out=$root/build/test/look; mkdir -p "$out"
cp "$root/original/Bubble Bobble.dsk" "$out/disk.dsk"
{
echo "put $build/BubbleBobble.nex /bubble/BubbleBobble.nex"
[ "$BUBBLE_NET" ] || echo "put $out/disk.dsk /bubble/disk.dsk"
[ "$BUBBLE_HZ" = 60 ] && echo 'autostart OUT 9275,5: OUT 9531,5'
echo 'autostart .cd "/bubble"'
[ "$BUBBLE_NET" ] || echo 'autostart MOVE "disk.dsk" TO "Bubble Bobble.dsk"'
echo 'autostart .nexload BubbleBobble.nex'
[ "$BUBBLE_NET" ] || printf 'no-network\nmame -nothrottle\n'
cat <<S
seconds $2
timeout 100
snap $4
$BUBBLE_SCENARIO
S
} > "$out/$1.scn"
BUBBLE_MAP=$build/tmp/BubbleBobble.map BUBBLE_KEYS=$3 BUBBLE_LOG=$out/$1.log PINESY_HARNESS_PROBE=$here/look.lua \
PINESY_HARNESS_RUNS=$out PINESY_HARNESS_IMAGES=$PINESY_HARNESS_IMAGES \
python3 "$PINESY_HARNESS/run.py" "$out/$1.scn" > "$out/$1.out" 2>&1
image=$(readlink "$out/$1/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$1/latest"
