// Run in the demo's plasmashell (plasmashell scripting API): replace Plasma's default panels
// with the Liquid Shell top bar and use the demo wallpaper. Safe to run more than once.
const topbar = "org.kde.liquidshell.topbar";
for (const p of panels()) {
    if (p.type !== topbar) {
        p.remove();
    }
}
if (!panels().some((p) => p.type === topbar)) {
    const p = new Panel(topbar);
    p.location = "top";
    p.height = 30;
    p.hiding = "none";
    p.floating = false;
}
for (const d of desktops()) {
    d.wallpaperPlugin = "org.kde.image";
    d.currentConfigGroup = ["Wallpaper", "org.kde.image", "General"];
    d.writeConfig("Image", "WALLPAPER_URL");
}
