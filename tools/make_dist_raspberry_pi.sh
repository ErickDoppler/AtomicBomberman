#!/bin/sh
# Refreshes dist_raspberry_pi/source from the repository: the same sources and game data as distlinux86 (identical files,
# which git stores once).  build.sh, README-FIRST.txt, the notices and source/libs/aarch64 of that folder are kept.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
sh "$ROOT/tools/make_distlinux86.sh"
D=$ROOT/dist_raspberry_pi/source
mkdir -p "$D"
for d in gen native platform rt DATA; do
  rm -rf "$D/$d"
  cp -r "$ROOT/distlinux86/source/$d" "$D/$d"
done
echo "dist_raspberry_pi/source refreshed"
