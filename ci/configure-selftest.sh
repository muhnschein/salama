#!/usr/bin/env bash
set -u

root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/bin"
cat >"$work/bin/cmake" <<'EOF'
#!/bin/sh
while [ "$1" != -B ]; do shift; done
mkdir -p "$2"
echo configured >"$2/CMakeCache.txt"
exit "${CMAKE_STATUS:-0}"
EOF
chmod +x "$work/bin/cmake"

configure() {
    PATH="$work/bin:$PATH" CMAKE_STATUS=$1 \
        make -s --no-print-directory -C "$root" configure BUILD="$work/build" >/dev/null 2>&1
    return $?
}

if configure 1; then
    echo "selftest: FAIL a failed cmake run passes make configure" >&2
    exit 1
fi
if ! configure 0 || [[ ! -f "$work/build/CMakeCache.txt" ]]; then
    echo "selftest: FAIL make configure doesn't recover" >&2
    exit 1
fi
rm "$work/build/CMakeCache.txt"
configure 1
if [[ -e "$work/build/CMakeCache.txt" ]]; then
    echo "selftest: FAIL a failed cmake run counts as configured" >&2
    exit 1
fi
echo "selftest: ok   a failed cmake run is tried again"
