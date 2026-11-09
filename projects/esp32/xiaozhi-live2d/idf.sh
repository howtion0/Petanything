#!/usr/bin/env bash
set -eu
project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$project_dir/scripts/idf-env.sh"
cd "$project_dir"
exec idf.py "$@"
