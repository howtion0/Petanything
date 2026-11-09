#!/usr/bin/env bash
set -eu
project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$project_dir/scripts/idf-env.sh"
cd "$project_dir"
python3 tools/apply_eaf_patch.py --check
exec idf.py "$@"
