#!/usr/bin/env bash
# Checks the order in which scripts/find-generator-python.sh selects a Python
# for the Mbed TLS generators. Fake interpreters stand in for real ones.
set -euo pipefail

cd "$(dirname "$0")/.."
script="$(pwd)/scripts/find-generator-python.sh"
bash_bin="$(command -v bash)"
root="$(mktemp -d)"
trap 'rm -rf "$root"' EXIT
failures=0

# make_python <dir> <name> good|bad [prefix argument]
# A good fake prints its own path, as sys.executable does. A bad one fails
# the import probe. With a prefix argument (py -3), other arguments fail.
make_python() {
    local dir="$1" name="$2" kind="$3" prefix="${4:-}"
    mkdir -p "$dir"
    {
        printf '#!%s\n' "$bash_bin"
        if [[ -n "$prefix" ]]; then
            printf '[[ "${1:-}" == %q ]] || exit 2\n' "$prefix"
        fi
        if [[ "$kind" == good ]]; then
            printf 'printf "%%s\\n" "$0"\n'
        else
            printf 'exit 1\n'
        fi
    } >"$dir/$name"
    chmod +x "$dir/$name"
}

# expect <case> <expected output or FAIL> <PATH> [OPENNOW_PYTHON]
expect() {
    local name="$1" want="$2" path="$3" explicit="${4:-}" got status=0
    got="$(env -i PATH="$path" OPENNOW_PYTHON="$explicit" "$bash_bin" "$script" 2>/dev/null)" || status=$?
    if [[ "$want" == FAIL ]]; then
        if [[ $status -ne 0 && -z "$got" ]]; then
            printf 'PASS %s\n' "$name"
            return
        fi
    elif [[ $status -eq 0 && "$got" == "$want" ]]; then
        printf 'PASS %s\n' "$name"
        return
    fi
    printf 'FAIL %s: want %s, got status %s output "%s"\n' "$name" "$want" "$status" "$got"
    failures=$((failures + 1))
}

make_python "$root/good3" python3 good
make_python "$root/bad3" python3 bad
make_python "$root/good" python good
make_python "$root/bad" python bad
make_python "$root/py" py good -3
make_python "$root/badpy" py bad -3
make_python "$root/explicit" python good
make_python "$root/explicitbad" python bad

expect "python3 on PATH is used first" "$root/good3/python3" "$root/good3:$root/good:$root/py"
expect "python follows a python3 without the modules" "$root/good/python" "$root/bad3:$root/good:$root/py"
expect "py -3 follows python3 and python" "$root/py/py" "$root/bad3:$root/bad:$root/py"
expect "no Python with the modules fails" FAIL "$root/bad3:$root/bad:$root/badpy"
expect "an empty PATH fails" FAIL "$root/none"
expect "OPENNOW_PYTHON comes before PATH" "$root/explicit/python" "$root/good3" "$root/explicit/python"
expect "OPENNOW_PYTHON without the modules fails" FAIL "$root/good3" "$root/explicitbad/python"

if [[ $failures -ne 0 ]]; then
    printf '%s find_generator_python cases failed\n' "$failures"
    exit 1
fi
printf 'PASS find_generator_python\n'
