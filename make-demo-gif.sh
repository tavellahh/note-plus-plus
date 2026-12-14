#!/bin/bash
#
# Note++ - makes docs/screenshots/demo.gif, the animation at the top of the README
# and the website. Needs ffmpeg (brew install ffmpeg) and a build with tests:
#   cmake -S . -B build -DNOTE_TESTS=ON && cmake --build build
#
set -e
cd "$(dirname "$0")"
FRAMES="$(mktemp -d)"
./build/tests/note_screenshots "$FRAMES" --demo
( cd "$FRAMES" && ffmpeg -loglevel error -y -f concat -safe 0 -i frames.txt \
    -vf "scale=880:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=192:stats_mode=diff[p];[b][p]paletteuse=dither=sierra2_4a:diff_mode=rectangle" \
    -loop 0 demo.gif )
cp "$FRAMES/demo.gif" docs/screenshots/demo.gif
echo "==> docs/screenshots/demo.gif (frames in $FRAMES: look at them before committing)"
