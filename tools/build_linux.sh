#!/bin/sh
# Builds the Linux version (WSL with Ubuntu 22.04, GCC 12; also for the Steam Deck) and puts it into bin/linux.
#   wsl sh /mnt/g/Tools/Games/DokoCount/tools/build_linux.sh
# The build directory lives in the Linux home (fast), the program is copied back beside the sources.
set -e
SRC="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$HOME/build/dokocount"
cmake -S "$SRC" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc-12 -DCMAKE_CXX_COMPILER=g++-12 \
      -DDOKO_BUILD_TESTS=ON
cmake --build "$BUILD" -j 8
mkdir -p "$SRC/bin/linux"
cp "$BUILD/DokoCount" "$SRC/bin/linux/"
# The unit tests in their independent parts at once (doccheck runs on Windows, where Doxygen is).
( cd "$BUILD" && ctest -R '^unit' --parallel 8 --output-on-failure )
echo "built: $SRC/bin/linux/DokoCount"
