#!/bin/sh
# Exercise the compiled CLI, including exit status, output and diagnostics.
set -eu
novac=${1:-./bin/novac}
mkdir -p build
work=$(mktemp -d build/novac-cli.XXXXXXXX)
trap 'rm -rf "$work"' EXIT
trap 'exit 1' HUP INT TERM
source_file="$work/input.nc"
count=0

fail() {
    echo "CLI case $count failed: $1" >&2
    cat "$source_file" >&2
    echo >&2
    cat "$work/out" "$work/err" >&2
    exit 1
}

run_case() {
    count=$((count + 1))
    expected_status=$1
    printf '%s' "$2" > "$source_file"
    shift 2
    status=0
    "$novac" "$@" "$source_file" > "$work/out" 2> "$work/err" || status=$?
    [ "$status" -eq "$expected_status" ] || fail "exit $status, expected $expected_status"
    if [ "$status" -eq 0 ]; then
        [ ! -s "$work/err" ] || fail 'unexpected stderr'
    fi
}

expect_error() {
    run_case 1 "$1"
    [ ! -s "$work/out" ] || fail 'partial state printed'
    grep -Fq "$source_file:$2:" "$work/err" || fail "missing source location $2"
    grep -Fq "[$3]" "$work/err" || fail "missing diagnostic code $3"
    grep -Fq "$4" "$work/err" || fail "missing message $4"
}

run_case 0 ''
[ ! -s "$work/out" ] || fail 'empty input printed state'

run_case 0 'set x = 1; if (0) { x = missing; } x = x + 1;'
[ "$(cat "$work/out")" = 'x = 2' ] || fail 'wrong result from lazy branch'

expect_error 'set x = 1;
set y = z + 1;' 2:9 guest.unknown-variable "'z'"
expect_error 'set x = 0;
  y = 2;' 2:3 guest.unknown-variable "'y'"
expect_error 'set x = 0;
set x = 2;' 2:5 guest.duplicate-variable "'x'"
expect_error 'set x = 999999999999999999999999999;' 1:9 guest.integer-literal 'out of range'
expect_error 'set x = 2147483647;
x = x + 1;' 2:7 guest.integer-overflow 'addition'
expect_error 'set x = 1;
set y = @;' 2:9 lexer.unexpected-character 'Unexpected character'
# Syntax must be checked before the first assignment attempts an invalid lookup.
expect_error 'x = missing;
set y = ;' 2:9 parser.no-rule 'expr'
expect_error 'set x = 1' 1:10 parser.unexpected-token 'SEMI'

run_case 0 'print(")");' --legacy
[ "$(tail -n 1 "$work/out")" = ')' ] || fail 'quoted parenthesis lost'
run_case 1 'cell octet x = 5; cell octet x = 7;' --legacy
grep -Fq "Duplicate cell declaration 'x'" "$work/err" || fail 'duplicate cell ignored'
run_case 1 'var x = 1; cell octet x = 3;' --legacy
grep -Fq "Duplicate cell declaration 'x'" "$work/err" || fail 'cell shadowed a local'

echo "CLI: $count checks passed."
