#!/usr/bin/env bash
set -euo pipefail

if [[ -n "${BASH_SOURCE:-}" ]]; then
  source_path="${BASH_SOURCE[0]}"
elif [[ -n "${ZSH_VERSION:-}" ]]; then
  source_path="${0:A}"
else
  source_path="$0"
fi

script_dir="$(cd -- "$(dirname -- "$source_path")" && pwd)"
sdk_root="$(cd -- "$script_dir/../.." && pwd)"

idf_path="${OPENLIVE2D_IDF_PATH:-$sdk_root/third_party/esp-idf}"
fallback_idf_path="/home/howtion/.espressif/v5.5.4/esp-idf-nogit"

if [[ ! -f "$idf_path/export.sh" && -f "$fallback_idf_path/export.sh" ]]; then
  idf_path="$fallback_idf_path"
fi

if [[ ! -f "$idf_path/export.sh" ]]; then
  cat >&2 <<EOF
ESP-IDF export.sh not found.
Expected SDK-local path: $sdk_root/third_party/esp-idf/export.sh
Fallback path: $fallback_idf_path/export.sh

Set OPENLIVE2D_IDF_PATH=/path/to/esp-idf or install/copy ESP-IDF v5.5.x there.
EOF
  exit 1
fi

export IDF_PATH="$idf_path"
# shellcheck source=/dev/null
. "$idf_path/export.sh"
