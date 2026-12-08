#!/bin/bash
set -uo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
CHANGELOG=$ROOT/docs/CHANGELOG.md

version=${1:-}
[[ $version =~ ^[0-9]+(\.[0-9]+)*$ ]] || {
    echo "usage: $0 <version>, digits and periods (got '$version')" >&2
    exit 2
}

notes=$(awk -v head="## [$version]" '
    /^## / { inside = (substr($0, 1, length(head)) == head); next }
    !inside { next }
    /^[ \t]*$/ { if (printed) blanks++; next }
    { while (blanks > 0) { print ""; blanks-- } print; printed = 1 }
' "$CHANGELOG")

[[ -n $notes ]] || {
    echo "release-notes: docs/CHANGELOG.md has no section for $version" >&2
    exit 1
}
printf '%s\n' "$notes"
