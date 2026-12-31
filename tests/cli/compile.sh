#!/bin/sh
# Test executable packaging without relying on the source tree at run time.
set -eu
qilarium=$1
clang=${2:-clang++}
work=$(mktemp -d "$PWD/qilarium-compile.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
trap 'exit 1' HUP INT TERM
# Resolve to absolute paths before changing the working directory.
case "$qilarium" in /*|?:/*|?:\\*) ;; *) qilarium="$PWD/$qilarium";; esac
case "$clang" in */*) case "$clang" in /*|?:/*|?:\\*) ;; *) clang="$PWD/$clang";; esac;; esac
mkdir -p "$work/source dir/sub" "$work/standalone"
source_file="$work/source dir/main.qlm"
cat > "$source_file" <<'QLM'
string module = "sub/hello.qlm";
import module;
if (input()) { language.grammar.add("repeat"); }
repeat 2 times { print(message()); }
int old = 7;
language.types.int.size = 8;
int fresh = 9;
print(sizeof(old), sizeof(fresh));
QLM
cat > "$work/source dir/sub/hello.qlm" <<'QLM'
import "../data.qlm";
export string message() { return greeting; }
QLM
printf '%s\n' 'export string greeting = "Hello Qilarium!";' > "$work/source dir/data.qlm"
case "$qilarium" in *.[eE][xX][eE]) suffix=.exe;; *) suffix=;; esac
program="$work/standalone/app with spaces$suffix"
# Compile does not execute the entry or request input.
"$qilarium" compile "$source_file" -o "$program" --module sub/hello.qlm --module data.qlm --clang "$clang" </dev/null
[ -f "$program" ]
# A missing compiler must fail without overwriting an existing executable.
if "$qilarium" compile "$source_file" -o "$program" --clang "$work/missing-compiler" > "$work/out" 2> "$work/err"; then
    echo 'Unexpected success with missing compiler' >&2; exit 1
fi
grep -Fq 'Cannot launch Clang driver' "$work/err"
# A source cannot be selected as its own executable output on POSIX.
if [ -z "$suffix" ]; then
    if "$qilarium" compile "$source_file" -o "$source_file" --clang "$clang" > "$work/out" 2> "$work/err"; then
        echo 'Unexpected source overwrite' >&2; exit 1
    fi
    grep -Fq 'Output would overwrite' "$work/err"
fi
# Packaged files are removed before execution; imports and grammar changes must still work.
rm -rf "$work/source dir"
actual=$(cd "$work/standalone" && printf 'true\n' | "./app with spaces$suffix" | tr -d '\r')
expected=$(printf 'Hello Qilarium!\nHello Qilarium!\n4 8')
[ "$actual" = "$expected" ] || { printf 'Unexpected output: %s\n' "$actual" >&2; exit 1; }
# Invalid source is not executed during compilation; runtime errors stay runtime errors.
printf '%s\n' 'print(1 / 0);' > "$work/error.qlm"
"$qilarium" compile "$work/error.qlm" -o "$work/error$suffix" --clang "$clang" </dev/null
if "$work/error$suffix" > "$work/out" 2> "$work/err"; then
    echo 'Expected runtime error' >&2; exit 1
fi
grep -Fq 'Division by zero' "$work/err"
echo 'Embedded executable checks passed.'
