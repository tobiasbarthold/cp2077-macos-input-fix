#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TARGET_DIR="${HOME}/.local/bin"

mkdir -p "${TARGET_DIR}"
install -m 755 "${SCRIPT_DIR}/cp2077-slide-fix" "${TARGET_DIR}/cp2077-slide-fix"

echo "Installed to ${TARGET_DIR}/cp2077-slide-fix"
echo "Run: cp2077-slide-fix status"
