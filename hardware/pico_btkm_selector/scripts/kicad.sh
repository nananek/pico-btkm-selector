#!/bin/sh
set -eu

HERE=$(cd "$(dirname "$0")/.." && pwd)
REPO=$(cd "$HERE/../.." && pwd)
BOARD_REL=${HERE#"$REPO"/}
IMAGE=${KICAD_IMAGE:-kicad/kicad:9.0}

exec docker run --rm --user 0:0 \
    -v "$REPO:/work" \
    -w "/work/$BOARD_REL" \
    "$IMAGE" "$@"
