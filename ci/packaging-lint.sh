#!/bin/bash
set -uo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
STRICT=${PACKAGING_LINT_STRICT:-0}
FAILED=0
SPEC=$ROOT/rpm/harbour-salama.spec
DESKTOP=$ROOT/harbour-salama.desktop

fail() {
    local id=$1 location=$2 message=$3
    printf 'ERROR [%s] [%s] %s\n' "$id" "$location" "$message"
    FAILED=1
    return 0
}

have() {
    local tool=$1
    if command -v "$tool" >/dev/null 2>&1; then
        return 0
    fi
    if [[ $STRICT == 1 ]]; then
        fail tool-missing "$tool" "required in CI (PACKAGING_LINT_STRICT=1)"
    else
        echo "SKIP  [$tool] not installed"
    fi
    return 1
}

if have rpmspec; then
    rpmspec -P "$SPEC" >/dev/null 2>&1 || fail spec rpm/harbour-salama.spec "$(rpmspec -P "$SPEC" 2>&1 | head -1)"
fi

if have desktop-file-validate; then
    desktop-file-validate "$DESKTOP" || fail desktop harbour-salama.desktop "desktop-file-validate failed"
fi

if have shellcheck; then
    mapfile -t scripts < <(find "$ROOT/ci" "$ROOT/icons" -name '*.sh' | sort)
    shellcheck --severity=style "${scripts[@]}" || fail shellcheck ci/ "shellcheck reported findings"
fi

TS_SOURCE=$ROOT/translations/harbour-salama.ts
sources_of() {
    local ts=$1
    grep -o '<source>[^<]*</source>' "$ts" | sort -u
    return 0
}
if have lrelease; then
    tmp=$(mktemp -d)
    for ts in "$ROOT"/translations/*.ts; do
        if ! out=$(lrelease -silent "$ts" -qm "$tmp/$(basename "${ts%.ts}").qm" 2>&1); then
            fail translations "translations/$(basename "$ts")" "lrelease failed: $out"
        elif grep -qi warning <<<"$out"; then
            fail translations "translations/$(basename "$ts")" "lrelease warns: $out"
        fi
    done
    rm -rf "$tmp"
fi
for ts in "$ROOT"/translations/*.ts; do
    [[ $ts == "$TS_SOURCE" ]] && continue
    diff -q <(sources_of "$TS_SOURCE") <(sources_of "$ts") >/dev/null || fail translations "translations/$(basename "$ts")" "source strings differ from harbour-salama.ts; run 'make translations'"
done
if have lupdate; then
    tmp=$(mktemp -d)
    cp "$ROOT"/translations/*.ts "$tmp/"
    if (cd "$ROOT" && lupdate -silent -no-obsolete -locations none -extensions cpp,h,qml qml src -ts "$tmp"/*.ts >/dev/null 2>&1); then
        for ts in "$ROOT"/translations/*.ts; do
            cmp -s "$ts" "$tmp/$(basename "$ts")" || fail translations "translations/$(basename "$ts")" "catalog is stale; run 'make translations' and commit"
        done
    else
        fail translations translations/ "lupdate failed"
    fi
    rm -rf "$tmp"
fi

while read -r ref; do
    [[ -f $ROOT/$ref ]] || fail docs-reference "$ref" "referenced but missing"
done < <(grep -rhoE 'docs/[A-Za-z0-9_./-]+\.md' "$ROOT/src" "$ROOT/qml" "$ROOT/tests" "$ROOT/ci" "$ROOT/rpm" "$ROOT/docs" "$ROOT/README.md" "$ROOT/Makefile" "$ROOT/CMakeLists.txt" 2>/dev/null | sort -u)

grep -q '^## \[Unreleased\]' "$ROOT/docs/CHANGELOG.md" 2>/dev/null || fail changelog docs/CHANGELOG.md "missing '## [Unreleased]' section"
permissions=$(sed -n 's/^Permissions=//p' "$DESKTOP" | tr ';' ' ')
for permission in $permissions; do
    grep -q "\b$permission\b" "$ROOT/docs/HARBOUR.md" 2>/dev/null || fail permissions docs/HARBOUR.md "Sailjail permission '$permission' is not documented"
done

spec_version=$(sed -n 's/^Version:[[:space:]]*//p' "$SPEC")
cmake_version=$(sed -n 's/^project(harbour-salama VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")
[[ $cmake_version == "$spec_version" ]] || fail version CMakeLists.txt "project VERSION '$cmake_version' is not the spec's Version '$spec_version'"
"$ROOT/ci/release-notes.sh" "$spec_version" >/dev/null || fail changelog docs/CHANGELOG.md "no '## [$spec_version]' section for the spec's Version"

for define in 'use_source_date_epoch_as_buildtime 1' 'clamp_mtime_to_source_date_epoch 1' '_buildhost [^ ]'; do
    grep -Eq "^%define $define" "$SPEC" || fail reproducible rpm/harbour-salama.spec "no '%define $define'"
done
spec_name=$(sed -n 's/^Name:[[:space:]]*//p' "$SPEC")
grep -q "^builddir=\"\$home/$spec_name\"\$" "$ROOT/ci/build-in-container.sh" ||
    fail reproducible ci/build-in-container.sh "build dir is not \$home/$spec_name; mb2 would look for another spec"

if [[ $FAILED -eq 0 ]]; then
    echo "packaging-lint: clean"
    exit 0
fi
exit 1
