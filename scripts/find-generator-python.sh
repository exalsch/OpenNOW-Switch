#!/usr/bin/env bash
# Prints the path of a Python 3 that can run the Mbed TLS file generators,
# which import jinja2 and jsonschema. Exits 1 when no such Python is found.
#
# Order: OPENNOW_PYTHON, then python3, python and the Windows "py -3"
# launcher from PATH. When OPENNOW_PYTHON is set, only that Python is tried.
# The devkitPro MSYS2 Python has no ssl module, so pip cannot install
# jsonschema into it; on Windows the "py -3" launcher then finds the
# Windows Python instead.
set -euo pipefail

probe='import jinja2, jsonschema, sys; print(sys.executable)'

# Prints the interpreter path when "$@" can import both modules.
try_python() {
    local out
    out="$("$@" -c "$probe" 2>/dev/null)" || return 1
    out="${out%$'\r'}"
    [[ -n "$out" ]] || return 1
    if command -v cygpath >/dev/null 2>&1; then
        out="$(cygpath -u "$out")"
    fi
    printf '%s\n' "$out"
}

if [[ -n "${OPENNOW_PYTHON:-}" ]]; then
    if try_python "$OPENNOW_PYTHON"; then
        exit 0
    fi
    printf 'OPENNOW_PYTHON=%s cannot import jinja2 and jsonschema\n' "$OPENNOW_PYTHON" >&2
    exit 1
fi

for name in python3 python; do
    if command -v "$name" >/dev/null 2>&1 && try_python "$name"; then
        exit 0
    fi
done

if command -v py >/dev/null 2>&1 && try_python py -3; then
    exit 0
fi

exit 1
