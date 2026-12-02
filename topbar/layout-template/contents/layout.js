// Add Panel → Liquid Shell Top Bar: a full-width bar at the top that windows don't cover.
var panel = new Panel("org.kde.liquidshell.topbar");
panel.location = "top";
panel.height = 30;
panel.hiding = "none";
panel.floating = false;
panel.alignment = "center";
panel.lengthMode = "fill";
