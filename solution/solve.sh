#!/bin/bash
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

mkdir -p /app/results

install -m 0755 "$HERE/solve.py" /app/results/solve.py

echo "Installed improved metal-surface detector at /app/results/solve.py"