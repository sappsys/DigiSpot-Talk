#!/usr/bin/env bash
# Print the product version derived from DigiSpotTalk.pro (the single source of truth).
#   scripts/version.sh            -> 0.45.07d
#   scripts/version.sh --code     -> 450704
#   scripts/version.sh --upstream -> 0.45.07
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

upstream=$(field DIGISPOTTALK_UPSTREAM_VERSION)
letter=$(field DIGISPOTTALK_LETTER)
if ! [[ $upstream =~ ^[0-9]+\.([0-9]+)\.([0-9]+)$ ]]; then
    echo "version.sh: bad DIGISPOTTALK_UPSTREAM_VERSION '$upstream'" >&2
    exit 1
fi
digits="${BASH_REMATCH[1]}${BASH_REMATCH[2]}"
if ! [[ $letter =~ ^[a-z]$ ]]; then
    echo "version.sh: DIGISPOTTALK_LETTER must be a..z, got '$letter'" >&2
    exit 1
fi
idx=$(( $(printf '%d' "'$letter") - 96 ))
code="${digits}$(printf '%02d' "$idx")"

case "${1:-}" in
    "")          printf '%s\n' "$upstream$letter" ;;
    --code)      printf '%s\n' "$code" ;;
    --upstream)  printf '%s\n' "$upstream" ;;
    --target-sdk) field 'android:ANDROID_TARGET_SDK_VERSION'; echo ;;
    --min-sdk)   field 'android:ANDROID_MIN_SDK_VERSION'; echo ;;
    *) echo "usage: $0 [--code|--upstream|--target-sdk|--min-sdk]" >&2; exit 2 ;;
esac
