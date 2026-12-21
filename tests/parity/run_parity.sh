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

    stdin_file="tests/parity/${base}.stdin"
    interp_out="$TMP_DIR/${base}.interp.out"
    comp_out="$TMP_DIR/${base}.comp.out"
    comp_bin="$TMP_DIR/${base}.bin"

    set +e
    if [[ -f "$stdin_file" ]]; then
        "$BIN" run "$src" < "$stdin_file" > "$interp_out"
    else
        "$BIN" run "$src" > "$interp_out"
    fi
    interp_rc=$?
    set -e

    "$BIN" build "$src" -o "$comp_bin"

    set +e
    if [[ -f "$stdin_file" ]]; then
        "$comp_bin" < "$stdin_file" > "$comp_out"
    else
        "$comp_bin" > "$comp_out"
    fi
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
