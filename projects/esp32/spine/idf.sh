#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
export PYTHONDONTWRITEBYTECODE=1
export XDG_CACHE_HOME="$root/.tools/cache"
export IDF_COMPONENT_CACHE_PATH="$root/.tools/component-cache"
if [ -n "${IDF_PATH:-}" ]; then
    . "$IDF_PATH/export.sh" >/dev/null
elif ! command -v idf.py >/dev/null 2>&1; then
    echo 'Activate ESP-IDF 5.5.x first or set IDF_PATH and IDF_TOOLS_PATH.' >&2
    exit 1
fi
cd "$root"
exec idf.py "$@"
