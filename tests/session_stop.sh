#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
set -eu
tests=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
sdk=$(cd "${1:?Pass Tinkerglass device/sdk}" && pwd)
root=$(cd "${2:-$tests/..}" && pwd)
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
cd "$temp"
mkdir -p sys mock/12/fd
# Only subprocesses run are this stand-in and its shell.
cat > mock_binder <<'SH'
#!/bin/sh
read -r cmd
read -r mode
test "$cmd" = m || exit 1
echo "$mode" >> requests
if test "$mode" = 1 && test -e retry; then
    mv retry retried
    exit 1
fi
if test -e buffered; then read -r cmd || exit 1; test "$cmd" = x || exit 1; fi
if test -e wrong; then mode=1; fi
printf 'wormode %s\ncmd excute succeed\n' "$mode"
if ! test -e buffered; then read -r cmd || true; fi
SH
chmod +x mock_binder
sed 's|/system/bin/test_binder|./mock_binder|' "$root/gen/tg_raw_stream_contract.h" >tg_raw_stream_contract.h
if [ "$(uname)" = Darwin ]; then
    touch sys/prctl.h sys/syscall.h
fi
cc -std=gnu11 -Wall -Wextra -Werror -O2 -I. -I"$tests/include" -I"$sdk" -I"$root" "$tests/session_stop.c" -o session_stop
./session_stop "${3:-current}"
