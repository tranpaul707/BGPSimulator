#!/bin/bash
# Runs the simulator on each benchmark and compares its sorted output with a checksum.
# The checksums come from the benchmarks' own expected output, not from this simulator.
# Usage, from the repo root: tests/check_benchmarks.sh <simulator> [threads] [benchmark...]
set -euo pipefail

sim="$1"
threads="${2:-0}"
shift; shift || true
[ $# -gt 0 ] || set -- prefix subprefix many

out="$(mktemp)"
trap 'rm -f "$out"' EXIT
failed=0
for name in "$@"; do
    dir="tests/benchmarks/$name"
    "$sim" input/CAIDA.txt "$dir/anns.csv" "$dir/rov_asns.csv" "$out" "$threads"
    got="$(LC_ALL=C sort "$out" | shasum -a 256 | cut -d' ' -f1)"
    if [ "$got" = "$(cat "$dir/expected.sha256")" ]; then
        echo "PASS $name"
    else
        echo "FAIL $name: output differs from the expected result"
        failed=1
    fi
done
exit $failed
