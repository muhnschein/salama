#!/bin/bash
# Regenerate launcher icon PNGs from icons/harbour-salama.svg at Harbour sizes.
# PNGs committed: device build needs no SVG tools.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")"
for size in 86 108 128 172; do
    mkdir -p "${size}x${size}"
    rsvg-convert -w "$size" -h "$size" harbour-salama.svg -o "${size}x${size}/harbour-salama.png"
done

# Cover pictures go to art/, installed beside QML. Not qml/: ci/harbour-check.sh allows
# only QML there.
#
# Own quick-action icons icons/cover/*.svg (platform's icon-cover-* covers rest:
# themeIcons() in src/settings/CoverSettings.cpp) -> art/cover/<name>-<size>-<ink>.png. Home
# screen draws file as-is, so one per Silica small-icon size at scales 1.0-2.0, white for
# dark ambience, black for light (as piirit). CoverSettings::iconSource picks. Sources
# white; black = recoloured. Filled, bold as platform's (tst_settings checks).
mkdir -p ../art/cover
rm -f ../art/cover/*.png
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for source in cover/*.svg; do
    name=$(basename "$source" .svg)
    sed 's/#ffffff/#000000/g' "$source" > "$work/$name-black.svg"
    for size in 32 40 48 56 64; do
        rsvg-convert -w "$size" -h "$size" "$source" -o "../art/cover/$name-$size-white.png"
        rsvg-convert -w "$size" -h "$size" "$work/$name-black.svg" \
            -o "../art/cover/$name-$size-black.png"
    done
done

# Home screen caches pictures by URL till it restarts: new drawings, new stamp in URL.
stamp=$(cat ../art/cover/*-*.png | sha256sum | cut -c1-12)
sed "s/^const char \*const IconDrawing = \".*\";\$/const char *const IconDrawing = \"$stamp\";/" \
    ../src/settings/CoverSettings.cpp > "$work/CoverSettings.cpp"
cat "$work/CoverSettings.cpp" > ../src/settings/CoverSettings.cpp
grep -q "IconDrawing = \"$stamp\"" ../src/settings/CoverSettings.cpp ||
    { echo "no IconDrawing in CoverSettings.cpp" >&2; exit 1; }

# Cover halftone (qml/components/CoverHalftone.qml): launcher bolt as dot field, white
# (cover tints with highlight colour). Bolt = harbour-salama.svg `bolt` polygon, read from
# there so cover follows launcher icon; 6.4 picture units per icon unit, centred. Dots
# largest inside bolt, thinning to foot; halo just outside; faint field elsewhere. Taller
# than any cover, cropped evenly so bolt stays centred. Drawn 2x, cover only scales down.
bolt=$(sed -n 's/.*id="bolt" points="\([^"]*\)".*/\1/p' harbour-salama.svg)
[ -n "$bolt" ] || { echo "no bolt polygon in harbour-salama.svg" >&2; exit 1; }
awk -v pitch=16 -v width=352 -v height=640 -v bolt="$bolt" '
function inside(x, y,    i, j, hit) {
    hit = 0
    for (i = 0; i < corners; i++) {
        j = i == 0 ? corners - 1 : i - 1
        if ((py[i] > y) != (py[j] > y) &&
            x < (px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]) + px[i]) {
            hit = !hit
        }
    }
    return hit
}
function distance(x, y,    i, j, dx, dy, t, ex, ey, d, best) {
    best = -1
    for (i = 0; i < corners; i++) {
        j = i == 0 ? corners - 1 : i - 1
        dx = px[i] - px[j]
        dy = py[i] - py[j]
        t = ((x - px[j]) * dx + (y - py[j]) * dy) / (dx * dx + dy * dy)
        t = t < 0 ? 0 : t > 1 ? 1 : t
        ex = px[j] + t * dx - x
        ey = py[j] + t * dy - y
        d = sqrt(ex * ex + ey * ey)
        if (best < 0 || d < best) {
            best = d
        }
    }
    return best
}
BEGIN {
    n = split(bolt, q, " ")
    corners = n / 2
    for (i = 0; i < corners; i++) {
        px[i] = q[2 * i + 1] * 6.4
        py[i] = q[2 * i + 2] * 6.4
        left = i == 0 || px[i] < left ? px[i] : left
        right = i == 0 || px[i] > right ? px[i] : right
        top = i == 0 || py[i] < top ? py[i] : top
        bottom = i == 0 || py[i] > bottom ? py[i] : bottom
    }
    tall = bottom - top
    dx = (width - (right - left)) / 2 - left
    dy = (height - tall) / 2 - top
    for (i = 0; i < corners; i++) {
        px[i] += dx
        py[i] += dy
    }
    top += dy
    printf "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\">\n", width, height
    small = 0.18 * pitch
    halo = 2.5 * pitch
    for (y = pitch / 2; y < height; y += pitch) {
        for (x = pitch / 2; x < width; x += pitch) {
            t = (y - top) / tall
            t = t < 0 ? 0 : t > 1 ? 1 : t
            big = 0.86 * pitch * (1 - 0.4 * t)
            if (inside(x, y)) {
                size = big
                strength = 1
            } else if ((d = distance(x, y)) < halo) {
                f = 1 - d / halo
                size = small + (0.75 * big - small) * f * f
                strength = 0.3 + 0.6 * f
            } else {
                size = small
                strength = 0.24 * (1 - 0.5 * y / height)
            }
            printf "<circle cx=\"%g\" cy=\"%g\" r=\"%.2f\" fill=\"#ffffff\" fill-opacity=\"%.3f\"/>\n",
                x, y, size / 2, strength
        }
    }
    print "</svg>"
}' > "$work/halftone.svg"
rsvg-convert -w 704 -h 1280 "$work/halftone.svg" -o ../art/cover/halftone.png

# Launcher icon, large, for tutorial first card (qml/components/TutorialCard.qml), at
# extra-large item size (max on target phone).
rsvg-convert -w 512 -h 512 harbour-salama.svg -o ../art/logo.png

# Fake pages for tutorial's tab grid sketch, at grid preview size: half screen wide.
mkdir -p ../art/tutorial
for source in tutorial/*.svg; do
    rsvg-convert -w 540 -h 1120 "$source" -o "../art/tutorial/$(basename "$source" .svg).png"
done
echo "icons rendered"
