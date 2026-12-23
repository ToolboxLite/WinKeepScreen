#!/bin/sh
# Build KeepScreen. Run in MSYS2 UCRT64 (gcc, windres and make on PATH).
#   ./build.sh               build and put the release file in dist/
#   ./build.sh --tag v1.2.3  also fail if the tag does not match res/app.rc
set -eu
cd "$(dirname "$0")"

die() { echo "build.sh: $*" >&2; exit 1; }

tag=""
while [ $# -gt 0 ]; do
    case "$1" in
        --tag) [ $# -ge 2 ] || die "--tag needs a value"; tag=$2; shift 2 ;;
        -h|--help) sed -n '2,4s/^# \{0,1\}//p' "$0"; exit 0 ;;
        *) die "unknown option: $1" ;;
    esac
done

# FILEVERSION a,b,c,d -> a.b.c
version=$(sed -n 's/^FILEVERSION[[:space:]]\{1,\}\([0-9]\{1,\}\),\([0-9]\{1,\}\),\([0-9]\{1,\}\),.*/\1.\2.\3/p' res/app.rc)
[ -n "$version" ] || die "FILEVERSION not found in res/app.rc"
[ -z "$tag" ] || [ "$tag" = "v$version" ] || die "tag $tag does not match res/app.rc (v$version)"

for tool in gcc windres make; do
    command -v "$tool" >/dev/null 2>&1 || die "$tool not found. Run this script in MSYS2 UCRT64."
done

make clean
make

mkdir -p dist
cp build/KeepScreen.exe dist/KeepScreen.exe
echo "KeepScreen $version: dist/KeepScreen.exe"
