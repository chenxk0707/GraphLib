#!/usr/bin/env sh
set -eu
root=$(CDPATH= cd "$(dirname "$0")" && pwd)
cxx="${CXX:-g++}"
if [ "${1:-}" = "--check" ]; then
    for header in "$root/include/GraphLib.hpp" "$root"/include/graphlib/*.hpp; do
        name=${header##*/}
        printf '#include "%s"\n' "$name" | "$cxx" -std=c++17 -Wall -Wextra -pedantic -I"$root/include" -I"$root/include/graphlib" -x c++ -fsyntax-only -
        echo "$name OK"
    done
    echo "GraphLib headers OK"
    exit 0
fi
mkdir -p "$root/build"
src="$root/app/main.cpp"
out="$root/build/graph_demo"
case "${1:-}" in
    *.cpp)
        if [ "$#" -ne 1 ] || [ ! -f "$1" ]; then
            echo "Usage: sh run.sh source.cpp" >&2
            exit 2
        fi
        case "$1" in
            /*) src="$1" ;;
            *) src="$PWD/$1" ;;
        esac
        out="$root/build/graph_program"
        shift
        ;;
esac
"$cxx" -std=c++17 -O2 -Wall -Wextra -pedantic -I"$root/include" "$src" -o "$out"
exec "$out" "$@"
