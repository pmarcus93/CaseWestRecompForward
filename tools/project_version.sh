#!/usr/bin/env bash
# Print the release number from the VERSION file, or fail when it is malformed.
#
# WHY IT EXISTS. A pre-release is "1.5.0-alpha.1", and some places take only numbers: Apple's
# CFBundleShortVersionString and CFBundleVersion, and a Windows version resource. Every
# script reads the number here, so none of them cuts the suffix off in its own way.
# runtime/project_version.cmake has the same rule for the build, and
# tools/project_version_test.sh checks that the two agree.
#
# Usage:  tools/project_version.sh [FILE]             1.5.0-alpha.1
#         tools/project_version.sh --numbers [FILE]   1.5.0
set -euo pipefail
NUMBERS=
[ "${1:-}" != --numbers ] || { NUMBERS=1; shift; }
FILE=${1:-$(cd "$(dirname "$0")/.." && pwd)/VERSION}
VERSION=$(cat "$FILE")
[[ $VERSION =~ ^([0-9]+\.[0-9]+\.[0-9]+)(-(alpha|beta|rc)\.[0-9]+)?$ ]] || {
    echo "FAIL: $FILE must hold MAJOR.MINOR.PATCH, with -alpha.N, -beta.N or -rc.N before a" \
         "full release; it says '$VERSION'" >&2
    exit 1
}
if [ -n "$NUMBERS" ]; then echo "${BASH_REMATCH[1]}"; else echo "$VERSION"; fi
