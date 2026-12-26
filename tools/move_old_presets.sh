#!/bin/sh
# Copy sounds saved by older versions (NN.bin, slots 1 to 99) to the first free user slots, 200 to 299.
# The originals are kept in presets-old/. Running it again does nothing.
set -eu
cd "${1:-$HOME/mostro}"; mkdir -p presets
for f in presets/[0-9][0-9].bin; do
  [ -e "$f" ] || continue
  n=200; while [ -e "presets/$n.bin" ]; do n=$((n+1)); done
  [ $n -le 299 ] || { echo "User bank full, $f left where it is"; exit 1; }
  mkdir -p presets-old
  [ ! -e "presets-old/${f#presets/}" ] || { echo "presets-old already has ${f#presets/}, stopping"; exit 1; }
  cp -p "$f" "presets/$n.new"; cmp "$f" "presets/$n.new"; sync; mv "presets/$n.new" "presets/$n.bin"; mv "$f" presets-old/
  echo "old slot $(basename "$f" .bin) -> user slot $((n-200)) ($n.bin)"
done
sync
