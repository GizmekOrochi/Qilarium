#!/bin/sh
# Exercise the compiled CLI, including exit status, output and diagnostics.
set -eu
qilarium=${1:-./bin/qilarium}
mkdir -p build
work=$(mktemp -d build/qilarium-cli.XXXXXXXX)
trap 'rm -rf "$work"' EXIT
trap 'exit 1' HUP INT TERM
source_file="$work/input.qlm"
count=0

fail() {
    echo "CLI case $count failed: $1" >&2
    cat "$source_file" >&2
    echo >&2
    cat "$work/out" "$work/err" >&2
    exit 1
}

# Native Windows processes emit CRLF even when called from Git Bash.
# Only remove a CR at the end of a line. Preserve data inside the line.
cr=$(printf '\r')
capture() {
    status=0
    "$qilarium" "$@" > "$work/out" 2> "$work/err" || status=$?
    case "$qilarium" in
        *.[eE][xX][eE])
            for stream in out err; do
                sed "s/${cr}\$//" "$work/$stream" > "$work/clean"
                mv "$work/clean" "$work/$stream"
            done
            ;;
    esac
}

run_case() {
    count=$((count + 1))
    expected_status=$1
    printf '%s' "$2" > "$source_file"
    shift 2
    capture "$@" "$source_file" < /dev/null
    [ "$status" -eq "$expected_status" ] || fail "exit $status, expected $expected_status"
    if [ "$status" -eq 0 ]; then
        [ ! -s "$work/err" ] || fail 'unexpected stderr'
    fi
}

run_case 0 'int main(){print(6*7);return 0;}' --language
[ "$(cat "$work/out")" = '42' ] || fail 'versioned program'
run_case 0 'void install(){language.grammar.add("repeat");} install(); repeat 2 times { print("ok"); }' --language
[ "$(grep -c "^ok$" "$work/out")" = 2 ] || fail 'deferred grammar'
run_case 1 'int a=1;language.types.int.size=8;int b=2;a+b;' --language
grep -Fq 'V0::int + V1::int' "$work/err" || fail 'mixed revision diagnostic'
printf '%s' 'export int f(){return 42;}' > "$work/math.qlm"
run_case 0 'import "math.qlm";print(f());' --language
[ "$(cat "$work/out")" = '42' ] || fail 'local import'
count=$((count + 1))
capture --eval 'int n=6; n*7;' < /dev/null
[ "$status" -eq 0 ] && [ "$(cat "$work/out")" = '42' ] || fail 'inline program'


# All commands below receive a fixed input stream, including those which must
# reject their arguments before opening a file or entering the prompt.
invoke() {
    count=$((count + 1))
    want=$1
    shift
    capture "$@" < "$work/stdin"
    [ "$status" -eq "$want" ] || fail "$* exited $status, expected $want"
}
output() {
    [ "$(cat "$work/out")" = "$1" ] ||
        fail "expected stdout '$1'"
}
contains() { grep -Fq -- "$1" "$work/out" || fail "missing stdout '$1'"; }
diagnostic() { grep -Fq -- "$1" "$work/err" || fail "missing stderr '$1'"; }
quiet() { [ ! -s "$work/err" ] || fail "unexpected stderr"; }
feed() { printf '%s\n' "$1" > "$work/stdin"; }

: > "$work/stdin"
invoke 0
contains 'Usage: qilarium'
quiet
for arg in help --help -h; do
    invoke 0 "$arg"
    for cmd in run compile check tokens ast repl trace eval --language; do
        contains "$cmd"
    done
    quiet
done
invoke 0 --version
grep -Eq '^Qilarium [0-9]+\.[0-9]+\.[0-9]+$' "$work/out" || fail 'version format'
version=$(cat "$work/out")
invoke 0 -v
output "$version"
invoke 2 --unknown
diagnostic 'unknown option'
output ''
for cmd in run compile check tokens ast trace eval --language --eval -e; do
    invoke 2 "$cmd"
    diagnostic 'usage:'
    output ''
done
invoke 2 compile a.qlm --unknown thing
diagnostic 'usage:'
invoke 2 compile a.qlm --include path
diagnostic 'usage:'
invoke 2 run a.qlm b.qlm
diagnostic 'usage:'
invoke 2 --version extra
diagnostic 'usage:'
invoke 2 repl extra
diagnostic 'usage:'
invoke 2 a.qlm b.qlm
diagnostic 'expected one file'
invoke 1 "$work/missing.qlm"
diagnostic 'missing.qlm'
invoke 1 "$work"
diagnostic 'cannot open file'

# File shorthand, explicit entry, paths with spaces, stdin and expression evaluation.
run_case 0 'int main(){print(21*2);return 0;}'
output 42
cp "$source_file" "$work/with spaces.qlm"
invoke 0 run "$work/with spaces.qlm"
output 42
invoke 0 -- "$source_file"
output 42
invoke 0 run -- "$source_file"
output 42
feed 'print(17);'
invoke 0 -
output 17
invoke 0 run -
output 17
invoke 0 eval 'int answer=40;answer+2'
output 42
invoke 0 -e '-6*7'
output -42
invoke 0 eval '3; // do not append another statement'
output 3
invoke 0 eval '7 // ignore semicolon ;'
output 7
invoke 0 eval 'print("ok");'
output ok
invoke 1 eval '1/0'
diagnostic 'Division by zero'
invoke 1 eval 'badName'
diagnostic '<eval>'
invoke 0 eval 'int a[2]={6,7};a[0]*a[1]'
output 42

# Static inspection cannot run code, load imports, prompt, or mutate the grammar.
run_case 0 'input();print("SIDE EFFECT");int x=1/0;import "missing.qlm";' check
output "$source_file: syntax OK (V0)"
run_case 1 'void unused(){
  int n=;
}' check
diagnostic "$source_file:2:3:"
run_case 1 'int n=1' check
diagnostic 'terminator'
run_case 1 'break;' check
diagnostic 'Unexpected break'
run_case 1 'void unused(code body){}' check
diagnostic 'Unknown type code'
run_case 1 'repeat 3 times { print(1); }' check
diagnostic "$source_file:1:"
dynamic='language.grammar.add("repeat");
repeat 2 times { print(7); }'
run_case 3 "$dynamic" check
output ''
diagnostic 'partial V0 analysis'
invoke 0 ast "$source_file"
contains 'Deferred'
diagnostic 'partial V0 analysis'
run_case 0 '2+3*4;' ast
output 'Program
  Expression
    Binary "+"
      Literal "int 2"
      Binary "*"
        Literal "int 3"
        Literal "int 4"'
run_case 0 'int twice(int a){return a*2;}' ast
contains 'Function "int twice"'
contains 'Parameter "int a"'
contains 'Return'
run_case 1 'int bad=;' ast
output ''
diagnostic 'Missing expression'
run_case 0 '/* hello */
  print("}");' tokens
contains '2:3  Identifier  "print"'
contains '2:9  String  "\"}\""'
contains '2:14  End  ""'
run_case 1 'int x=@;' tokens
diagnostic "$source_file:1:7"
diagnostic 'lexer.unexpected-character'
feed 'int value=42;'
invoke 0 tokens -
contains 'Integer  "42"'
invoke 0 check -
output '<stdin>: syntax OK (V0)'
invoke 0 ast -
contains 'Binding "value"'

# Trace the executed path, including revisions, failed evaluations and nested units.
printf '%s' "$dynamic" > "$source_file"
invoke 0 trace "$source_file"
output '7
7'
diagnostic 'V1 <- V0'
diagnostic 'V0 -> V1'
diagnostic 'parent=#1'
diagnostic "$source_file:2"
diagnostic 'Active V1'
feed 'print(5); int a=1/0;'
invoke 1 trace -
output 5
diagnostic 'Execution (2 units)'
diagnostic 'Division by zero'
feed 'language.types.int.size=8; print(V0::types::int.bits);'
invoke 0 trace -
output 32
diagnostic 'Active V1'
feed 'if(false){print(0);} print(1);'
invoke 0 trace -
output 1
diagnostic 'Active V0'

# Imports are relative to the importer, bounded by the entry file's directory.
mkdir -p "$work/project/sub"
printf '%s' 'export int helper(){return 9;}' > "$work/project/sub/helper.qlm"
printf '%s' 'import "helper.qlm";export int f(){return helper()+1;}' > "$work/project/sub/math.qlm"
printf '%s' 'import "sub/math.qlm";print(f());' > "$work/project/main.qlm"
invoke 0 "$work/project/main.qlm"
output 10
printf '%s' 'import "../math.qlm";' > "$work/project/main.qlm"
invoke 1 "$work/project/main.qlm"
diagnostic 'outside program directory'
if ln -s ../math.qlm "$work/project/link.qlm" &&
   [ -L "$work/project/link.qlm" ]; then
    printf '%s' 'import "link.qlm";' > "$work/project/main.qlm"
    invoke 1 "$work/project/main.qlm"
    diagnostic 'outside program directory'
else
    echo "SKIP: symbolic links unavailable"
fi
feed 'import "math.qlm";'
invoke 1 -
diagnostic 'unable to resolve'

# Interactive sessions keep variables and syntax, and recover after errors.
feed 'int x=6
x*7
:q
print("unreachable");'
invoke 0 repl
contains 'nc> 42'
if grep -Fq unreachable "$work/out"; then fail 'quit did not exit'; fi
quiet
feed 'int twice(int n) {
  return 2*n;
}
twice(21)
:quit'
invoke 0 repl
contains '... '
contains 'nc> 42'
quiet
feed 'int n=1
do {
  n++;
}
while(n<3);
n
:exit'
invoke 0 repl
contains 'nc> 3'
quiet
feed '1/0
21*2'
invoke 0 repl
diagnostic 'Division by zero'
contains 'nc> 42'
feed 'if(true){
:cancel
3+5'
invoke 0 repl
contains 'nc> 8'
quiet
feed 'if(true){'
invoke 1 repl
diagnostic 'incomplete input'
feed ':help
:unknown
:version'
invoke 0 repl
contains ':history'
contains 'nc> V0'
diagnostic 'Unknown REPL command'
feed 'language.grammar.add("repeat");
:history
:version
repeat 2 times { print("hello"); }
:reset
:version'
invoke 0 repl
contains 'V1 <- V0'
contains 'nc> V1'
contains 'nc> V0'
[ "$(grep -c hello "$work/out")" -eq 2 ] || fail 'grammar not retained'
quiet
feed 'int old=5;
:reset
old'
invoke 0 repl
diagnostic 'Unknown name old'
feed 'int x=3;
}
// recovery
x+1'
invoke 0 repl
diagnostic 'Unexpected closing delimiter'
contains 'nc> 4'

# Program input is separate from the file containing the code.
printf '%s' 'if(input()){language.grammar.add("repeat");} repeat 2 times { print(3); }' > "$source_file"
feed true
invoke 0 "$source_file"
output '3
3'
feed false
invoke 1 "$source_file"
output ''
diagnostic "$source_file:1:"
echo "CLI: $count checks passed."
