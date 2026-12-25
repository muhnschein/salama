#!/usr/bin/env bash
set -u

root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
script="$root/ci/verify-release.sh"
status=0
cases=0
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

check() {
    local why=$1
    shift
    cases=$((cases + 1))
    if "$@"; then
        echo "selftest: ok   $why"
    else
        echo "selftest: FAIL $why" >&2
        status=1
    fi
    return 0
}

run() {
    out=$(PATH="$work/bin" SALAMA_WORKDIR="$work/run" "$script" "$@" 2>"$work/err")
    code=$?
    err=$(<"$work/err")
    return 0
}

mkdir -p "$work/bin"
for tool in sh dirname cat id tail sed grep; do
    ln -s "$(command -v "$tool")" "$work/bin/$tool"
done

mapfile -t options < <(sed -n '/^while /,/^done/p' "$script" | grep -oE -- '--[a-z]+(-[a-z]+)*' | sort -u)
check "the script's options are found" [ "${#options[@]}" -ge 8 ]

run --help
check "--help succeeds" [ "$code" -eq 0 ]
for option in "${options[@]}"; do
    check "--help names $option" grep -qE -- "(^|[ ,])$option([ ,]|\$)" <<<"$out"
done
check "--help prints no code" [ "$(grep -cE '\$|usage\(\)' <<<"$out")" -eq 0 ]
help=$out

run --no-such-option
check "an unknown option can't be checked" [ "$code" -eq 3 ]
check "an unknown option is named" grep -q "unknown option --no-such-option" <<<"$err"
check "an unknown option shows the help" [ "${err#*$'\n'}" = "$help" ]
run --rpm
check "a missing value can't be checked" [ "$code" -eq 3 ]
check "a missing value shows the help" [ "$err" = "$help" ]

run
check "no engine stops it" [ "$code" -eq 1 ]
check "no engine is said" grep -q "needs Podman or Docker" <<<"$err"

cat >"$work/bin/docker" <<'EOF'
#!/bin/sh
[ "$1" = info ] || exit 0
echo "Client:"
echo "a warning" >&2
echo "ERROR: permission denied while connecting" >&2
exit 1
EOF
chmod +x "$work/bin/docker"
run
check "Docker out of reach stops it" [ "$code" -eq 1 ]
check "Docker out of reach is said" grep -q "Docker is installed but can't be reached" <<<"$err"
check "Docker's own error is shown" grep -q "ERROR: permission denied while connecting" <<<"$err"
check "Docker isn't asked for again" [ "$(grep -c "needs Podman" <<<"$err")" -eq 0 ]

echo "selftest: $cases case(s)"
if [[ "$status" -ne 0 ]]; then
    echo "selftest: FAILED" >&2
fi
exit "$status"
