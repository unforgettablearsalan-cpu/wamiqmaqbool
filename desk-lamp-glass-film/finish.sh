#!/bin/sh
# finish.sh workdir [framesdir]: type, glow and grade on the rendered frames, then encode. Loudness: two-pass to -14 LUFS.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); cd "$1"; FR=${2:-frames}
M=$(ffmpeg -hide_banner -nostats -i sound.wav -af loudnorm=I=-14:TP=-1.5:LRA=11:print_format=json -f null - 2>&1 | sed -n '/^{/,/^}/p')
g() { echo "$M" | sed -n "s/.*\"$1\" : \"\([^\"]*\)\".*/\1/p"; }
AF="loudnorm=I=-14:TP=-1.5:LRA=11:measured_I=$(g input_i):measured_TP=$(g input_tp):measured_LRA=$(g input_lra):measured_thresh=$(g input_thresh):offset=$(g target_offset):linear=true,aresample=48000"
C="-pix_fmt yuv420p -vf scale=out_color_matrix=bt709:out_range=tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv -movflags +faststart"
IN="-f rawvideo -pix_fmt rgb24 -s 1080x1920 -r 24 -i -"
./comp "$FR" 1080 1920 0 480 1 - | ffmpeg -v error -y $IN -i sound.wav -map 0:v -map 1:a $C -c:v libx264 -preset slow -crf 13 -af "$AF" -c:a aac -b:a 256k -t 20 "$HERE/desk-lamp-glass-film.mp4"
ffmpeg -v error -y -i "$HERE/desk-lamp-glass-film.mp4" -map 0 $C -c:v libx264 -preset slow -crf 23 -maxrate 4M -bufsize 8M -c:a copy "$HERE/desk-lamp-glass-film-web.mp4"
ffmpeg -v error -y -ss 18 -i "$HERE/desk-lamp-glass-film.mp4" -frames:v 1 -q:v 2 "$HERE/poster.jpg"
