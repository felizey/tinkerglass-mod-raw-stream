#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
sdk=$(cd "${1:?Pass Tinkerglass device/sdk}" && pwd)
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
cd "$temp"
for test in autostart_test boot_worker_test; do
    cc -std=gnu11 -Wall -Wextra -Werror -I"$root" -I"$root/gen" -I"$root/tests/include" -I"$sdk" "$root/tests/$test.c" -pthread -ldl -o "$test"
    "./$test"
done
