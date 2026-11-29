#!/bin/sh
set -eu

HERE=$(cd "$(dirname "$0")/.." && pwd)
REPO=$(cd "$HERE/../.." && pwd)
BOARD_REL=${HERE#"$REPO"/}
# Keep the default pinned to the tested image digest. Override KICAD_IMAGE
# only when intentionally testing another KiCad build.
IMAGE=${KICAD_IMAGE:-kicad/kicad:9.0@sha256:e638b79b0321f29395a5b783e94bb9f3c73303e8da15da27b8f5cb4b67a37729}

exec docker run --rm --user 0:0 \
    -v "$REPO:/work" \
    -w "/work/$BOARD_REL" \
    "$IMAGE" "$@"
