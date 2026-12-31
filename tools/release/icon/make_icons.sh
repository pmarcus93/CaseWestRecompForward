#!/usr/bin/env bash
# Draws the app's icon in every format from cw_runtime.svg, which is our own art: no picture of
# the game ships. Run it on a Mac when the art changes and commit the results, so that
# packaging a release needs none of these tools.
#
#   cw_runtime.png    the AppImage's, 256 px
#   cw_runtime.ico    the Windows exe's, six sizes (runtime/host/cw_runtime.rc.in)
#   cw_runtime.icns   the Mac app's. The art is a full square, and a Mac icon is a rounded tile
#                     of 824 px in a 1024 px canvas: recent versions of macOS put any other
#                     shape on a grey tile of their own
#
# Usage:  tools/release/icon/make_icons.sh       needs rsvg-convert (brew install librsvg)
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
SVG=$HERE/cw_runtime.svg
command -v rsvg-convert >/dev/null || { echo "FAIL: no rsvg-convert (brew install librsvg)" >&2; exit 1; }
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

rsvg-convert -w 256 -h 256 "$SVG" -o "$HERE/cw_runtime.png"

for n in 16 32 48 64 128 256; do rsvg-convert -w "$n" -h "$n" "$SVG" -o "$WORK/$n.png"; done
python3 - "$WORK" "$HERE/cw_runtime.ico" <<'PY'
import struct, sys
work, out = sys.argv[1:]
sizes = (16, 32, 48, 64, 128, 256)
pictures = [open(f"{work}/{n}.png", "rb").read() for n in sizes]
at, head = 6 + 16 * len(sizes), struct.pack("<3H", 0, 1, len(sizes))
for n, p in zip(sizes, pictures):
    head += struct.pack("<4B2H2I", n % 256, n % 256, 0, 0, 1, 32, len(p), at)   # 0 is 256
    at += len(p)
open(out, "wb").write(head + b"".join(pictures))
PY

{
    echo '<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 1024 1024">'
    echo '<clipPath id="macTile"><rect x="100" y="100" width="824" height="824" rx="185" ry="185"/></clipPath>'
    echo '<g clip-path="url(#macTile)"><svg x="100" y="100" width="824" height="824" viewBox="0 0 1024 1024" xmlns:xlink="http://www.w3.org/1999/xlink">'
    sed '1s/<svg[^>]*>//' "$SVG"
    echo '</g></svg>'
} > "$WORK/tile.svg"
SET=$WORK/cw_runtime.iconset
mkdir "$SET"
for n in 16 32 128 256 512; do
    rsvg-convert -w "$n" -h "$n" "$WORK/tile.svg" -o "$SET/icon_${n}x${n}.png"
    rsvg-convert -w $((n * 2)) -h $((n * 2)) "$WORK/tile.svg" -o "$SET/icon_${n}x${n}@2x.png"
done
iconutil -c icns "$SET" -o "$HERE/cw_runtime.icns"
ls -l "$HERE"/cw_runtime.*
