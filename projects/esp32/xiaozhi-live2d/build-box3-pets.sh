#!/usr/bin/env bash
set -eu
project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$project_dir/scripts/idf-env.sh"
cd "$project_dir"
exec idf.py -B build-box3-pets -DPET_BOX3_RESOURCES=ON -DIDF_TARGET=esp32s3 \
    -DSDKCONFIG="$project_dir/sdkconfig.box3-pets" \
    -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.esp32s3;sdkconfig.defaults.box3;sdkconfig.defaults.box3-pets" build
