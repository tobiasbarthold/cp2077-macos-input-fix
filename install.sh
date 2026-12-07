#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TARGET_DIR="${HOME}/.local/bin"
LA_DIR="${HOME}/Library/LaunchAgents"
LOG_DIR="${HOME}/Library/Logs"
LABEL="com.tobiasbarthold.gamemode-pause-monitorcontrol"
PLIST="${LA_DIR}/${LABEL}.plist"

mkdir -p "${TARGET_DIR}" "${LA_DIR}" "${LOG_DIR}"
install -m 755 "${SCRIPT_DIR}/cp2077-slide-fix" "${TARGET_DIR}/cp2077-slide-fix"
echo "Installed ${TARGET_DIR}/cp2077-slide-fix"

if [[ -d "/Applications/MonitorControl.app" || "${1:-}" == "--with-monitorcontrol-daemon" ]]; then
  cc -O2 -Wall -Wextra "${SCRIPT_DIR}/gamemode-pause-monitorcontrol.c" -o "${TARGET_DIR}/gamemode-pause-monitorcontrol"
  cat > "${PLIST}" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>Label</key>
    <string>${LABEL}</string>
    <key>ProgramArguments</key>
    <array>
        <string>${TARGET_DIR}/gamemode-pause-monitorcontrol</string>
    </array>
    <key>RunAtLoad</key>
    <true/>
    <key>KeepAlive</key>
    <true/>
    <key>StandardOutPath</key>
    <string>${LOG_DIR}/gamemode-pause-monitorcontrol.log</string>
    <key>StandardErrorPath</key>
    <string>${LOG_DIR}/gamemode-pause-monitorcontrol.log</string>
</dict>
</plist>
EOF
  UID_NUM="$(id -u)"
  launchctl bootout "gui/${UID_NUM}/${LABEL}" 2>/dev/null || true
  launchctl bootstrap "gui/${UID_NUM}" "${PLIST}"
  echo "Installed & started LaunchAgent: ${LABEL}"
fi

echo "Done! Run: cp2077-slide-fix status"
