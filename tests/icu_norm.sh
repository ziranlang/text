#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "$TMPDIR/icu-norm.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
cc -std=c99 tests/icu_norm.c -licuuc -o "$out/native"
"$out/native" > "$out/expected"
../../ziran build tests/icu_norm.c --target zx -o "$out/norm.zx"
../../ziran run "$out/norm.zx" > "$out/actual"
diff -u "$out/expected" "$out/actual"
