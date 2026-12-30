#!/usr/bin/env bash
# Build the Sentry SDK for C and C++, for crash reports, and install it:
#
#   scripts/build-sentry-sdk.sh sentry-sdk
#   cmake -S app -B build -DELABTSAOT2_SENTRY=ON -DCMAKE_PREFIX_PATH="$PWD/sentry-sdk" ...
#
# Run it in an MSYS2 CLANG64 shell, with the packages clang, lld, llvm-tools,
# cmake and ninja (pacboy names) and unzip. MSYS2 has no package of the SDK,
# and the SDK does not support MinGW's GCC.
set -euo pipefail

SDK_VERSION=0.17.8
SDK_SHA256=3040e052b657edbb69401b00b21b31d381d7fbfce33576bd22f3e32f58d89401

if [ $# -ne 1 ] || [ "${MSYSTEM:-}" != CLANG64 ]; then
  echo "usage, in an MSYS2 CLANG64 shell: $0 INSTALL_FOLDER" >&2
  exit 2
fi
mkdir -p "$1"
install=$(cygpath -m "$(cd "$1" && pwd)")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

curl -sSfL --retry 3 -o "$work/sdk.zip" \
  "https://github.com/getsentry/sentry-native/releases/download/${SDK_VERSION}/sentry-native.zip"
echo "${SDK_SHA256}  $work/sdk.zip" | sha256sum -c -
unzip -q "$work/sdk.zip" -d "$work/source"

# llvm-ml assembles the few MASM files of Crashpad, the crash handler
cmake -S "$(cygpath -m "$work/source")" -B "$(cygpath -m "$work/build")" -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_ASM_MASM_COMPILER="$(cygpath -m "$(command -v llvm-ml)")" \
  -DCMAKE_ASM_MASM_FLAGS=-m64 \
  -DSENTRY_BACKEND=crashpad -DCRASHPAD_ZLIB_SYSTEM=OFF \
  -DSENTRY_BUILD_TESTS=OFF -DSENTRY_BUILD_EXAMPLES=OFF \
  -DCMAKE_INSTALL_PREFIX="$install"
cmake --build "$(cygpath -m "$work/build")"
cmake --install "$(cygpath -m "$work/build")"
