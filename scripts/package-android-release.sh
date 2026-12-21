#!/usr/bin/env bash
# The published APK is the same release-signed build as a local install.
set -euo pipefail
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
exec "$root/scripts/build-android.sh" "$@"
