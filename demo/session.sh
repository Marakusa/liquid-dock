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

if [[ -n "${LIQUIDSHELL_PLASMA:-}" ]]; then
    # Plasma with the Liquid Shell top bar, loaded from build/ (not installed). kded runs the
    # app-menu service that apps export their menus to.
    kded6 &
    QT_PLUGIN_PATH="$root/build/bin${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}" QML_IMPORT_PATH="$root/build/bin" \
        plasmashell --no-respawn &
    (
        for _ in $(seq 50); do
            qdbus6 org.kde.plasmashell /PlasmaShell >/dev/null 2>&1 && break
            sleep 0.2
        done
        sleep 1
        qdbus6 org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript \
            "$(sed "s|WALLPAPER_URL|file://$here/wallpaper.jpg|" "$here/topbar-layout.js")"
    ) &
else
    qml6 "$here/wallpaper.qml" &
fi
exec "${LIQUIDDOCK_BIN:-$root/build/bin/liquid-dock}" ${LIQUIDDOCK_ARGS:-}
