#!/usr/bin/env bash
# Fails if a source file includes a header that it does not use.
#
# Usage:
#   scripts/check-includes.sh -p BUILD_DIR FILE...       (compile_commands.json in BUILD_DIR)
#   scripts/check-includes.sh FILE... -- COMPILER_ARGS   (no compile database)
#
# It runs clang-include-cleaner on each file and reports the includes it would
# remove. It does not ask for missing includes. An include that a file needs
# for a reason the tool cannot see (a header that provides names through
# another one, or Qt's <QtTest>) is kept by ending its line with
# '// IWYU pragma: keep'.
#
# CLANG_INCLUDE_CLEANER names the tool. By default it is clang-include-cleaner,
# or else the newest clang-include-cleaner-N (Ubuntu's clang-tools-N package).

set -uo pipefail

tool=${CLANG_INCLUDE_CLEANER:-}
if [[ -z $tool ]]; then
  if command -v clang-include-cleaner >/dev/null; then
    tool=clang-include-cleaner
  else
    tool=$(compgen -c clang-include-cleaner- | sort -V | tail -n 1)
  fi
fi
if [[ -z $tool ]] || ! command -v "$tool" >/dev/null; then
  echo "$0: clang-include-cleaner not found (install clang-tools)" >&2
  exit 2
fi
db_args=()
files=()
compiler_args=()
while (($#)); do
  case $1 in
    -p) db_args=(-p "$2"); shift 2 ;;
    --) shift; compiler_args=(-- "$@"); break ;;
    *) files+=("$1"); shift ;;
  esac
done
if ((${#files[@]} == 0)); then
  echo "usage: $0 -p BUILD_DIR FILE... | $0 FILE... -- COMPILER_ARGS" >&2
  exit 2
fi

status=0
for file in "${files[@]}"; do
  # Compiler warnings go to stderr; the tool prints its changes to stdout
  if ! out=$("$tool" "${db_args[@]}" --insert=false --print=changes "$file" "${compiler_args[@]}" 2>/dev/null); then
    echo "$file: clang-include-cleaner could not analyse this file"
    status=1
    continue
  fi
  while IFS= read -r line; do
    if [[ $line == "- "* ]]; then
      echo "$file: unused include ${line#- }"
      status=1
    fi
  done <<<"$out"
done
exit $status
