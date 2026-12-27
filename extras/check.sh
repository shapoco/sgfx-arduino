#!/bin/bash
# Checks the library: arduino-lint, and the smoke test and the examples compiled
# for each board. With SHAPOGFX_PATH set, also that the generated files are up
# to date.
# Usage: extras/check.sh [fqbn ...]
# Needs arduino-cli, arduino-lint, the cores esp32:esp32 and rp2040:rp2040, and the
# library "Adafruit ILI9341" (without it the examples are skipped).
set -u
cd "$(dirname "$0")/.."

boards=("$@")
if [ ${#boards[@]} -eq 0 ]; then
  boards=(esp32:esp32:esp32 esp32:esp32:esp32s3 esp32:esp32:esp32p4
          rp2040:rp2040:rpipico rp2040:rp2040:rpipico2)
fi

out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
failed=0

if [ -n "${SHAPOGFX_PATH:-}" ]; then
  python3 extras/generate.py --check || failed=1
fi
# A sketch cannot include files of another one, so the examples hold copies
for f in display.h scene.h; do
  cmp "examples/Hello3D/$f" "examples/Hello3D_Parallel/$f" || failed=1
done
arduino-lint --library-manager "${LINT_MODE:-submit}" --compliance strict "$PWD" || failed=1

sketches=(extras/smoke_test)
if arduino-cli lib list "Adafruit ILI9341" | grep -q ILI9341; then
  sketches+=(examples/*/)
else
  echo 'skipped the examples: install the driver with: arduino-cli lib install "Adafruit ILI9341"'
fi

# One sketch after the other, each for all boards at once, sharing the cores of
# the PC
jobs=$(( ($(nproc) + ${#boards[@]} - 1) / ${#boards[@]} ))
for sketch in "${sketches[@]}"; do
  sketch=${sketch%/}
  echo "== $sketch"
  pids=()
  for b in "${boards[@]}"; do
    arduino-cli compile -b "$b" -j "$jobs" --warnings default --library . \
      --build-path "$out/${sketch##*/}_${b//:/_}" "$sketch" \
      >"$out/${b//:/_}.log" 2>&1 &
    pids+=($!)
  done
  for i in "${!boards[@]}"; do
    log="$out/${boards[$i]//:/_}.log"
    if wait "${pids[$i]}"; then
      echo "ok      ${boards[$i]}: $(grep -m1 -E '^Sketch uses' "$log")"
      grep -E 'warning:' "$log" | sort -u
    else
      echo "FAILED  ${boards[$i]}"
      grep -E -A4 'error' "$log" | head -40
      failed=1
    fi
  done
done
exit $failed
