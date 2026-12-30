#!/bin/sh
# Run the examples in separate processes, including intentional failures.
set -eu
root=$PWD
cli=$root/bin/novac
work=$root/doc/_build
mkdir -p "$work"
tmp=$(mktemp -d "$work/check.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
cd doc/examples
count=0
while read -r name mode status; do
    input=/dev/null
    if test -f "$name.in"; then input="$name.in"; fi
    case "$mode" in
        cpp) set -- "$work/hosts/$name" ;;
        repl) set -- "$cli" repl; input="$name.qlm" ;;
        *) set -- "$cli" "$mode" "$name.qlm" ;;
    esac
    actual=0
    "$@" < "$input" > "$tmp/out" 2> "$tmp/err" || actual=$?
    if [ "$actual" -ne "$status" ]; then
        printf '%s failed with status %s (expected %s)\n' "$name" "$actual" "$status" >&2
        cat "$tmp/err" >&2
        exit 1
    fi
    for channel in out err; do
        reference=/dev/null
        if test -f "$name.$channel"; then reference="$name.$channel"; fi
        diff -u "$reference" "$tmp/$channel" || { echo "Mismatch in $name ($channel)" >&2; exit 1; }
    done
    count=$((count+1))
done < cases.tsv
echo "$count handbook cases passed."

