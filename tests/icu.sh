#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "$TMPDIR/icu.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
# Isolate the production validator from unrelated matcher and walker symbols.
engine=../../../../harmony/harmony/xcode/codex-rs/file-search/src/engine.c
sed -n '/^static bool utf8(/,/^}/p' "$engine" > "$out/validator.h"
test -s "$out/validator.h"
for name in icu icu_search icu_engine; do
  cc -std=c99 -I"$out" "tests/$name.c" -licuuc -o "$out/native"
  "$out/native" > "$out/expected"
  ../../ziran build "tests/$name.c" -I"$out" --target zx -o "$out/$name.zx"
  ../../ziran run "$out/$name.zx" > "$out/actual"
  diff -u "$out/expected" "$out/actual"
done
