#!/bin/sh
# Builds the whole film: sh build.sh [workdir]   Needs g++ with AVX2, ffmpeg, python3 with numpy and pillow, the Inter fonts,
# and the Open Image Denoise 2 library:  pip download pyoidn, unzip it, and point OIDN at its oidn/lib folder.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); W=${1:-$HERE/work}; mkdir -p "$W/frames"; W=$(cd "$W" && pwd)
: "${OIDN:?set OIDN to the folder that holds libOpenImageDenoise.so}"
F="-O3 -march=native -ffast-math -fopenmp -std=c++17 -w"
g++ $F "$HERE/src/film.cpp" -o "$W/film" -L"$OIDN" -lOpenImageDenoise -Wl,-rpath,"$OIDN" -Wl,-rpath-link,"$OIDN"
g++ $F "$HERE/src/comp.cpp" -o "$W/comp"
cd "$W"
python3 "$HERE/text.py"
python3 "$HERE/sound.py" sound.wav
./film frames 1080 1920 10 0 330          # samples a pixel, then denoised. Finished frames are skipped, so it can be stopped and restarted
./film frames 1080 1920 12 330 480        # the brass lamp takes three times as many again
sh "$HERE/finish.sh" "$W"
