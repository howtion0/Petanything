#!/usr/bin/env bash
set -eu
project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export IDF_PYTHON_CHECK_CONSTRAINTS="${IDF_PYTHON_CHECK_CONSTRAINTS:-0}"
source "$project_dir/scripts/idf-env.sh"
cd "$project_dir"
python3 tools/apply_uart_uhci_patch.py --check
exec python3 scripts/build.py espressif/esp32-s31-cb-v1-1-live2d --name esp32-s31-cb-v1-1-live2d --language zh-CN --wake-word disabled "$@"
