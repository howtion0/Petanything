#!/usr/bin/env bash
# Source this file from an entry point; callers may select IDF_PATH and IDF_TOOLS_PATH.
set -eu
export PYTHONDONTWRITEBYTECODE=1
export IDF_COMPONENT_CHECK_NEW_VERSION="${IDF_COMPONENT_CHECK_NEW_VERSION:-0}"
if [ -n "${IDF_PATH:-}" ]; then
    if [ ! -f "$IDF_PATH/export.sh" ]; then
        echo "IDF_PATH must point to an ESP-IDF checkout containing export.sh." >&2
        exit 2
    fi
    source "$IDF_PATH/export.sh" >/dev/null
elif ! command -v idf.py >/dev/null 2>&1; then
    echo "Activate the documented ESP-IDF version, or set IDF_PATH and IDF_TOOLS_PATH." >&2
    exit 2
fi
