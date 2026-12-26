#!/bin/sh
# Runs Karen on a computer, on a pretend street. From the project's folder: sh test/run.sh
set -e; mkdir -p out; C="main/brain.c main/talk.c main/gfx.c main/karen_face.c"; Q="-D_GNU_SOURCE -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=all"
for t in link home; do gcc $Q -o out/$t test/$t.c main/brain.c main/talk.c -lm; out/$t; done      # extenders and second routers, and being carried from room to room
for t in lines again torture soak; do gcc $Q -o out/$t test/$t.c $C main/ui.c -lm; done
out/lines || true; out/again; for s in 1 2 3 4; do out/torture $s; done; out/soak      # every line, her memory, nonsense from the radio with random buttons, and twelve hours
for t in alone watch; do gcc $Q -o out/$t test/$t.c $C -lm; done; out/alone 1; out/watch 10      # left alone for five hours, and what you'd see in ten minutes
