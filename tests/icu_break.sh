#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "$TMPDIR/icu-break.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
cc -std=c99 tests/icu_break.c -licuuc -o "$out/native"
"$out/native" > "$out/expected"
../../ziran build tests/icu_break.c --target zx -o "$out/break.zx"
../../ziran run "$out/break.zx" > "$out/actual"
diff -u "$out/expected" "$out/actual"
