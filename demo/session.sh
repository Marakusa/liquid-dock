#!/usr/bin/env bash
# Runs inside the nested KWin, which has set WAYLAND_DISPLAY (and DISPLAY for Xwayland).
here="$(cd "$(dirname "$0")" && pwd)"
root="$(dirname "$here")"

if [[ -n "${LIQUIDDOCK_ORIG_QT_PLUGIN_PATH:-}" ]]; then
    export QT_PLUGIN_PATH="$LIQUIDDOCK_ORIG_QT_PLUGIN_PATH"
else
    unset QT_PLUGIN_PATH
fi
unset LIQUIDDOCK_ORIG_QT_PLUGIN_PATH

# Apps started through D-Bus activation must also land in this session.
dbus-update-activation-environment WAYLAND_DISPLAY DISPLAY XDG_CONFIG_HOME XDG_DATA_DIRS XDG_CURRENT_DESKTOP 2>/dev/null || true

qml6 "$here/wallpaper.qml" &
exec "${LIQUIDDOCK_BIN:-$root/build/bin/liquid-dock}" ${LIQUIDDOCK_ARGS:-}
