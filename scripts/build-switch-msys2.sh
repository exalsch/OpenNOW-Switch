#!/usr/bin/env bash
set -euo pipefail

export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
export DEVKITA64="${DEVKITA64:-$DEVKITPRO/devkitA64}"
export PATH="/mingw64/bin:$DEVKITPRO/tools/bin:$DEVKITA64/bin:$DEVKITPRO/portlibs/switch/bin:$PATH"

cd "$(dirname "$0")/.."

detect_build_jobs() {
    if command -v nproc >/dev/null 2>&1; then
        nproc
    elif command -v sysctl >/dev/null 2>&1; then
        sysctl -n hw.ncpu
    else
        printf '4\n'
    fi
}

# The Mbed TLS bootstrap runs Python generators that import jinja2 and
# jsonschema. CMake takes the first Python it finds on PATH, so put a Python
# with both modules first when the default python3 cannot import them.
use_generator_python() {
    local python default cache cached
    if ! python="$(bash scripts/find-generator-python.sh)"; then
        if [[ -n "${OPENNOW_PYTHON:-}" ]]; then
            exit 1
        fi
        printf 'WARNING: no Python with jinja2 and jsonschema was found. A fresh Mbed TLS bootstrap fails without them. Set OPENNOW_PYTHON to a Python that has both modules.\n' >&2
        return 0
    fi
    default="$(command -v python3 || true)"
    if [[ -z "$default" || "$(dirname "$python")" != "$(dirname "$default")" ]]; then
        PATH="$(dirname "$python"):$PATH"
        export PATH
    fi
    printf 'Mbed TLS generators use %s\n' "$python"

    # A configured Mbed TLS build keeps the Python it found first. Remove it
    # when that Python cannot run the generators, so that it is configured again.
    cache=build/switch/extern/libpeer/mbedtls-prefix/src/mbedtls-build/CMakeCache.txt
    if [[ -f "$cache" ]]; then
        cached="$(sed -n 's/^_\{0,1\}Python3_EXECUTABLE:[A-Z]*=//p' "$cache" | head -n 1)"
        if [[ -n "$cached" ]] && ! "$cached" -c 'import jinja2, jsonschema' >/dev/null 2>&1; then
            printf 'Removing the Mbed TLS build that uses %s\n' "$cached"
            rm -rf build/switch/extern/libpeer/mbedtls-prefix
        fi
    fi
}

use_generator_python

opennow_build_jobs="${OPENNOW_BUILD_JOBS:-$(detect_build_jobs)}"
opennow_version="${OPENNOW_VERSION:-$(bash scripts/read-version.sh)}"

cmake -B build/switch -G Ninja -DOPENNOW_VERSION="$opennow_version"
cmake --build build/switch --target cjson mbedtls srtp2 usrsctp -j"$opennow_build_jobs"
cmake --build build/switch --target SwitchNOW.nro -j"$opennow_build_jobs"

printf '\nBuilt: %s\n' "$(pwd)/build/switch/SwitchNOW.nro"
