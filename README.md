# Liquid Dock (KDE)

<img width="2025" height="123" alt="image" src="https://github.com/user-attachments/assets/108038d6-71d1-43d6-99c6-8200363f7c23" />

A macOS-style dock for KDE Plasma 6 on Wayland, with a "liquid glass" look. Two parts:

- **`effect/`: the `liquidglass` KWin effect.** It draws the glass behind the dock: a mostly
  clear squircle slab whose rim refracts the wallpaper, with a thin specular edge. It also slides
  the dock away while a window overlaps it, and brings it back while the pointer is at the bottom
  screen edge or on the dock. Maximizing a window makes it fill the screen above the dock
  instead, keeping its corners and shadow (maximize again to go back); with Ctrl held it's a
  normal maximize that covers the dock. Wayland apps can't see what's behind them, so this
  part has to live in the compositor.
- **`dock/`: the dock app (`liquid-dock`, C++ and QML).** It uses Plasma's task manager model,
  so it works with real apps:
  - pinned apps, then running apps that aren't pinned, then Downloads and Trash;
  - click to launch (the icon bounces), to bring the app's windows forward, or, if the app is
    focused, to minimize it;
  - drag icons sideways to reorder them; hold a dragged file over a running app's icon to bring
    it forward, or drop the file on an icon to open it with that app; drop an app shortcut
    (a `.desktop` file, e.g. from the desktop) to pin that app where it's dropped;
  - running-app dots, magnification on hover, the app name as a tooltip;
  - when there are too many icons for the screen's width, they get smaller (magnified icons
    keep their full size);
  - minimized windows go into their app's icon (Magic Lamp and similar effects), also when
    minimized from the title bar;
  - a right-click menu: the app's windows, its desktop actions (New Private Window, …), recent
    files with Forget Recent Files, New Window, Keep in Dock, Edit Application… and Quit.

Built and tested against KWin 6.8.3 / Qt 6.12.

## Install

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
sudo cmake --install build
```

Then load the effect into the running KWin and start the dock:

```sh
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect liquidglass
liquid-dock &
```

To start the dock at login:

```sh
cp /usr/share/applications/org.kde.liquiddock.desktop ~/.config/autostart/
```

The effect is enabled by default once installed and only applies to `liquid-dock`'s window, so
it needs no configuration. Only one dock runs per session; launching it again does nothing.

**After every KWin update, rebuild and reinstall the effect.** KWin's effect API isn't stable,
and KWin won't load an effect built for another version (the dock then has no glass).

## Remove

```sh
rm ~/.config/autostart/org.kde.liquiddock.desktop
pkill -x liquid-dock
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect liquidglass
sudo xargs rm < build/install_manifest.txt
```

Pinned apps are kept in `~/.config/liquid-dock/liquid-dock.conf`.

## Try it in a nested session first

```sh
./demo/run.sh
```

This opens a nested KWin in a window, with the effect loaded from `build/` (nothing installed),
a wallpaper and the dock. It has its own D-Bus session and config directory
(`demo/state/config`), so apps launched from the dock open inside the demo. App data
(`~/.local/share`) is shared with your session. `DEMO_WIDTH` / `DEMO_HEIGHT` set the screen
size; delete `demo/state/` to reset it.

## Effect settings

Optional, in `~/.config/kwinrc`, group `[Effect-liquidglass]`. Reload with
`qdbus6 org.kde.KWin /KWin reconfigure`.

| Key | Default | Meaning |
|---|---|---|
| `MatchDockClass` | `liquid-dock` | Dock-type (layer-shell) windows whose class contains this get glass |
| `MatchCaption` | *(empty)* | …or windows with exactly this title |
| `MatchClass` | *(empty)* | …or any window whose class contains this |
| `CornerRadius` | 46 | Corner size in px (≤0 = pill) |
| `Squircle` | 3 | Corner superellipse exponent (2 = circular, higher = boxier) |
| `BezelWidth` | 18 | Width of the refracting rim in px |
| `Refraction` | 12 | Max displacement at the rim in px |
| `Aberration` | 0.12 | Colour fringing in the rim (0 = off) |
| `BlurRadius` | 1.0 | Slight frosting in px |
| `Saturation` | 1.08 | Backdrop saturation |
| `Tint` | `255,255,255,10` | Tint colour, alpha = strength |
| `Highlight` | 0.3 | Specular rim strength |
| `ShapeInsetTop` | 80 | Top strip of the window that isn't glass (room for magnified and bouncing icons) |
| `ShapeInsetBottom` | 0 | Bottom strip of the window that isn't glass |
| `DodgeWindows` | true | Hide the dock while a normal window overlaps it |
| `DodgeIgnore` | *(empty)* | Window titles that never hide the dock |
| `HideDuration` | 280 | Hide/show animation length in ms |
| `RevealOnEdge` | true | Pointer at the bottom screen edge shows a hidden dock until the pointer leaves it |
| `RevealHideDelay` | 400 | How long after the pointer leaves a revealed dock it hides again, in ms |
| `FillOnMaximize` | true | Maximizing a window fills the area above the dock instead (Ctrl held: real maximize) |
| `FillGap` | 0 | Space between a filled window and the dock, in px |
| `FillAnimationDuration` | 150 | Length of the fill animation in ms (0 = none) |

`ShapeInsetTop` must match the dock's `headroom` in `dock/qml/Main.qml`.

## Files

| Path | What |
|---|---|
| `effect/` | The KWin effect (C++ and GLSL), modelled on KWin's blur effect |
| `dock/main.cpp` | App setup, one instance per Wayland display |
| `dock/dockbackend.*` | Desktop actions, recent files, opening URLs, layer-shell margins and input region |
| `dock/qml/Main.qml` | Dock window, task model, layout, magnification, click handling, menu |
| `dock/qml/DockIcon.qml` | One icon: magnification, bounce, running dot, tooltip |
| `demo/` | Nested test session |

## Known limitations

- A Plasma panel on the bottom edge sits under the dock. Move it, or set it to auto-hide.
- Gwenview Importer's desktop file claims Gwenview's windows (`StartupWMClass=gwenview`), so a
  running Gwenview can show up as the importer. The demo works around it with a private copy of
  that file; on your desktop, a copy without the `StartupWMClass` line in
  `~/.local/share/applications/` does the same.
- The dock is on one screen only (the one KWin picks for it).
- The dock resizes its window while magnifying. If that shows jitter, the fix is a fixed-size
  window that tells the effect the glass width another way.
- Glass is skipped while the window is being scaled (open/close animations, overview).
- Dodging is done by the compositor: the dock app isn't told it was hidden.
- Colours are clamped to SDR.
