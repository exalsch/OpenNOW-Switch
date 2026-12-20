#!/usr/bin/env bash
# Prints the names of one group (streaming or host) from tests/header_only_tests.txt.
# A malformed line or an empty group is an error, so that a typo cannot drop a test.
set -euo pipefail

cd "$(dirname "$0")/.."
awk -v group="$1" '
    /^[[:space:]]*(#|$)/ { next }
    NF != 2 || ($1 != "streaming" && $1 != "host") {
        printf "%s:%d: expected \"streaming <name>\" or \"host <name>\": %s\n", FILENAME, FNR, $0 > "/dev/stderr"
        bad = 1
        exit
    }
    $1 == group { print $2; found = 1 }
    END { exit bad || !found }
' tests/header_only_tests.txt
