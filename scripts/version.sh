#!/usr/bin/env bash
# Print the product version from DigiSpotTalk.pro (the single source of truth).
#   scripts/version.sh        -> 1.0.0
#   scripts/version.sh --tag  -> v1.0.0   (git tag and GitHub release name)
#   scripts/version.sh --code -> 1000000  (Android package code)
#   scripts/version.sh --target-sdk / --min-sdk
# Fails (non-zero) if anything cannot be parsed; callers must not fall back.
set -euo pipefail
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
pro=$root/DigiSpotTalk.pro

field() {
    local v
    v=$(sed -n "s/^$1[[:space:]]*=[[:space:]]*//p" "$pro" | head -1 | tr -d '[:space:]')
    if [ -z "$v" ]; then
        echo "version.sh: $1 not found in $pro" >&2
        exit 1
    fi
    printf '%s' "$v"
}

ver=$(field DIGISPOTTALK_VERSION)
if ! [[ $ver =~ ^([1-9][0-9]*)\.(0|[1-9][0-9]{0,2})\.(0|[1-9][0-9]{0,2})$ ]]; then
    echo "version.sh: DIGISPOTTALK_VERSION must look like 1.0.0, got '$ver'" >&2
    exit 1
fi
code=$(( BASH_REMATCH[1] * 1000000 + BASH_REMATCH[2] * 1000 + BASH_REMATCH[3] ))

case "${1:-}" in
    "")          printf '%s\n' "$ver" ;;
    --tag)       printf 'v%s\n' "$ver" ;;
    --code)      printf '%s\n' "$code" ;;
    --target-sdk) field 'android:ANDROID_TARGET_SDK_VERSION'; echo ;;
    --min-sdk)   field 'android:ANDROID_MIN_SDK_VERSION'; echo ;;
    *) echo "usage: $0 [--tag|--code|--target-sdk|--min-sdk]" >&2; exit 2 ;;
esac
