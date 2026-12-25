#!/bin/bash
cd /home/user/lamp-film
for r in "0 108" "402 534" "108 186" "186 264" "264 402"; do ./film buf/final 1080 1920 3 $r 5 >> tmp/final.log 2>&1 || exit 1; done
for f in $(seq 534 599); do ln -f buf/final/0533.bin buf/final/0$f.bin; done
echo done > tmp/final.done
