#!/bin/sh
# A public header must have a test file under the same relative path.
set -eu
find src/include -type f -name '*.hpp' | while IFS= read -r header; do
    relative=${header#src/include/}
    test_file=tests/${relative%.hpp}_tests.cpp
    if ! test -s "$test_file" || ! grep -Eq '^TEST\(' "$test_file"; then
        printf 'Missing test suite for %s (expected %s)\n' "$header" "$test_file" >&2
        exit 1
    fi
done
