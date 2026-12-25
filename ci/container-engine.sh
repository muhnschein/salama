#!/bin/sh
# shellcheck disable=SC2154

pick_engine() {
    engine=${SALAMA_ENGINE:-}
    if [ -z "$engine" ]; then
        if command -v docker >/dev/null 2>&1 && docker info >/dev/null 2>&1; then
            engine=docker
            docker --version 2>/dev/null | grep -qi podman && engine=podman
        elif command -v podman >/dev/null 2>&1; then
            engine=podman
        elif command -v docker >/dev/null 2>&1; then
            echo "$prog: Docker is installed but can't be reached; is it running," \
                 "and is $(id -un) in the docker group? It says:" >&2
            docker info 2>&1 >/dev/null | tail -n 1 | sed 's/^/    /' >&2
            exit 1
        else
            echo "$prog: needs Podman or Docker; with the Sailfish SDK, use sfdk build" >&2
            exit 1
        fi
    fi
    case "$engine" in
        docker | podman) ;;
        *) echo "$prog: SALAMA_ENGINE is '$engine', not docker or podman" >&2; exit 2 ;;
    esac
    command -v "$engine" >/dev/null 2>&1 || {
        echo "$prog: $engine asked for, not installed" >&2
        exit 1
    }

    rootless=0
    if [ "$engine" = podman ]; then
        [ "$(podman info --format '{{.Host.Security.Rootless}}' 2>/dev/null)" = true ] && rootless=1
    else
        docker info --format '{{.SecurityOptions}}' 2>/dev/null | grep -q rootless && rootless=1
    fi
    return 0
}

ctr_run() {
    if [ "$engine" = podman ]; then
        podman run --rm --security-opt label=disable "$@"
    else
        docker run --rm "$@"
    fi
    return
}

ctr_pull() {
    ref=$1
    "$engine" image inspect "$ref" >/dev/null 2>&1 && return 0
    "$engine" pull "$ref" && return 0
    if [ "$engine" = podman ] && [ "$rootless" = 1 ]; then
        echo "$prog: if Podman said 'insufficient UIDs or GIDs': upstream SDK image's build user is" \
             "uid 100000, beyond default 65536 subordinate ids (docs/VERIFYING.md):" >&2
        echo "    sudo usermod --add-subuids 100000-599999 --add-subgids 100000-599999 $(id -un)" >&2
        echo "    podman system migrate" >&2
    fi
    return 1
}
