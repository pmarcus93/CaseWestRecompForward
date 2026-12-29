#!/usr/bin/env bash
# Checks the two readers of the VERSION file against the same list of good and bad versions:
# tools/project_version.sh (the packaging scripts) and runtime/project_version.cmake (the
# build). Exit 1 = a check failed.
set -uo pipefail
cd "$(dirname "$0")/.."
F=$(mktemp); P=$(mktemp); trap 'rm -f "$F" "$P"' EXIT
echo "include($PWD/runtime/project_version.cmake)
message(\"numbers=\${CW_PROJECT_VERSION_NUMBERS}\")" > "$P"
bad=0
check() { # $1 = what the file holds, $2 = the numbers expected, empty = must be refused
    printf '%b' "$1" > "$F"
    local full num rc=1
    full=$(tools/project_version.sh "$F" 2>/dev/null) || full=
    num=$(tools/project_version.sh --numbers "$F" 2>/dev/null) || num=
    local built
    built=$(cmake -DCW_VERSION_FILE="$F" -P "$P" 2>&1) && rc=0
    [ $rc = 1 ] || [ "$built" = "numbers=$2" ] || rc="0 with $built"
    local want=${2:+$(printf '%b' "$1")} wantrc=1
    [ -z "$2" ] || wantrc=0
    if [ "$full" = "$want" ] && [ "$num" = "$2" ] && [ "$rc" = $wantrc ]; then
        echo "ok   '$1' -> '${num:-refused}'"
    else
        echo "FAIL '$1': script '$full' and '$num', cmake exit $rc"; bad=1
    fi
}
check '1.5.0-alpha.1\n' 1.5.0
check '1.5.0-beta.12\n' 1.5.0
check '1.5.0-rc.1\n'    1.5.0
check '1.5.0\n'         1.5.0
check '1.5.0'           1.5.0
check '10.20.30\n'      10.20.30
check '1.5\n'           ''
check '1.5.0-alpha\n'   ''
check '1.5.0-alpha.\n'  ''
check '1.5.0-gamma.1\n' ''
check '1.5.0alpha.1\n'  ''
check 'v1.5.0\n'        ''
check '1.5.0 \n'        ''
check '1.5.0\n1.6.0\n'  ''
check ''                ''
V=$(tools/project_version.sh) && echo "ok   VERSION is $V" || bad=1
exit $bad
