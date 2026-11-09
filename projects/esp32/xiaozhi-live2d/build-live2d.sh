#!/usr/bin/env bash
set -eu
project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$project_dir/scripts/idf-env.sh"
cd "$project_dir"
exec python3 scripts/build.py waveshare/esp32-s3-touch-amoled-1.8-live2d --name esp32-s3-touch-amoled-1.8-live2d --language zh-CN --wake-word disabled "$@"
