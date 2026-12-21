#!/usr/bin/env bash
set -euo pipefail

BIN="./build/catherine"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

count=0
for src in examples/*.rine; do
    base="$(basename "$src" .rine)"
    if [[ "$base" == "helper_math" ]]; then
        continue
    fi

    interp_out="$TMP_DIR/${base}.interp.out"
    comp_out="$TMP_DIR/${base}.comp.out"
    comp_bin="$TMP_DIR/${base}.bin"

    set +e
    "$BIN" run "$src" > "$interp_out"
    interp_rc=$?
    set -e

    "$BIN" build "$src" -o "$comp_bin"

    set +e
    "$comp_bin" > "$comp_out"
    comp_rc=$?
    set -e

    if [[ "$interp_rc" -ne "$comp_rc" ]]; then
        echo "[FAIL] $src: exit code mismatch (interp=$interp_rc, compiler=$comp_rc)"
        exit 1
    fi
    if ! diff -u "$interp_out" "$comp_out"; then
        echo "[FAIL] $src: stdout mismatch between interpreter and compiler"
        exit 1
    fi
    count=$((count + 1))
done

echo "[PASS] parity ($count example programs match identically)"
