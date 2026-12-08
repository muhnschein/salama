#!/bin/sh

set -eu

prog=build-in-container
sfos=${1:-${SALAMA_SFOS:-5.2.0.15}}
arch=aarch64

case "$sfos" in
    *[!0-9.]* | '') echo "$prog: '$sfos' is not a dotted SDK version" >&2; exit 2 ;;
    *) ;;
esac

repo_root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
cd "$repo_root"

# shellcheck source=ci/container-engine.sh
. "$repo_root/ci/container-engine.sh"
pick_engine
echo ">> using $engine$([ "$rootless" = 1 ] && echo ' (rootless)')"

image=${SALAMA_SDK_IMAGE:-$(awk -v v="$sfos" '$1 == v { print $2; exit }' ci/sdk-images)}
[ -n "$image" ] || {
    echo "$prog: no image pinned for $sfos in ci/sdk-images; set SALAMA_SDK_IMAGE" >&2
    exit 1
}

if [ -z "${SOURCE_DATE_EPOCH:-}" ]; then
    SOURCE_DATE_EPOCH=$(git log -1 --format=%ct 2>/dev/null || true)
fi
if [ -z "$SOURCE_DATE_EPOCH" ]; then
    echo "$prog: warning: not a git checkout and no SOURCE_DATE_EPOCH;" \
         "package dates will be today's, so it won't match a release" >&2
else
    dirty=$(git status --porcelain 2>/dev/null || true)
    if [ -n "$dirty" ]; then
        echo "$prog: warning: these changes aren't committed; they go into the" \
             "package, so it won't match a release:" >&2
        echo "$dirty" | head -10 >&2
    fi
fi

[ ! -f build/CMakeCache.txt ] || {
    echo "$prog: build/ holds a host build (make check); run 'make clean' first" >&2
    exit 1
}

ctr_pull "$image"

targets=$(ctr_run "$image" sb2-config -l 2>/dev/null || true)
target=$(echo "$targets" | grep -- "-$arch\$" | tail -1 || true)
[ -n "$target" ] || {
    echo "$prog: no $arch target in $image; it has:" >&2
    echo "$targets" >&2
    exit 1
}

uid=$(ctr_run "$image" id -u)
gid=$(ctr_run "$image" id -g)
# shellcheck disable=SC2016
home=$(ctr_run "$image" sh -c 'echo $HOME')

builddir="$home/harbour-salama"

keep_id=0
[ "$engine" = podman ] && [ "$rootless" = 1 ] && keep_id=1

in_image() {
    if [ "$keep_id" = 1 ]; then
        set -- --userns=keep-id:uid="$uid",gid="$gid" "$@"
    fi
    ctr_run -v "$repo_root:$builddir" "$@"
}
hand_to() {
    owner=$1
    in_image --user root "$image" chown -R "$owner" "$builddir"
}
give_back() {
    if [ "$rootless" = 1 ]; then hand_to 0:0 || true
    else hand_to "$(id -u):$(id -g)" || true
    fi
}
if [ "$keep_id" = 0 ]; then
    trap give_back EXIT
    hand_to "$uid:$gid"
fi

echo ">> building in $image, target $target"
# shellcheck disable=SC2016
in_image --privileged --hostname salama-build -w "$builddir" \
    -e TARGET="$target" \
    ${SOURCE_DATE_EPOCH:+-e SOURCE_DATE_EPOCH="$SOURCE_DATE_EPOCH"} "$image" \
    /bin/bash -c 'set -e
        mb2 -t "$TARGET" -X build-init
        mb2 -t "$TARGET" -X build-requires ||
            echo "build-in-container: mb2 build-requires failed; the build may stop on a missing BuildRequires" >&2
        mb2 -t "$TARGET" -X build --no-check'

if [ "$keep_id" = 0 ]; then
    give_back
    trap - EXIT
fi

echo
echo "RPMs:"
find RPMS -name '*.rpm' 2>/dev/null || echo "  (none under RPMS/)"
