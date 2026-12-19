#!/usr/bin/env python3
"""Fetch WindUI's icon source set (Lucide) as white 128px PNGs for LMGUI.

WindUI (Footagesus/WindUI) uses the Lucide pack via Footagesus/Icons.
Requires network + rsvg-convert (librsvg). Run: python3 tools/gen_icons.py
"""
import concurrent.futures
import os
import subprocess
import tempfile
import urllib.request

OUT = os.path.join(os.path.dirname(__file__), "..", "app", "src", "main", "assets", "lm")
BASE = "https://raw.githubusercontent.com/lucide-icons/lucide/main/icons/{}.svg"

# LMGUI asset name -> Lucide icon name (all names exist in WindUI's lucide set).
ICONS = {
    # functional icons
    "icon_aim.png": "focus",
    "icon_target.png": "target",
    "icon_crosshair.png": "crosshair",
    "icon_esp.png": "scan-eye",
    "icon_eye.png": "eye",
    "icon_box.png": "box",
    "icon_line.png": "route",
    "icon_mem.png": "cpu",
    "icon_hud.png": "monitor",
    "icon_lock.png": "lock",
    "icon_info.png": "info",
    "icon_radar.png": "radar",
    "icon_shield.png": "shield-check",
    "icon_health.png": "heart-pulse",
    "icon_speed.png": "zap",
    "icon_dist.png": "ruler",
    "icon_skull.png": "skull",
    "icon_set.png": "settings",
    # WindUI / Lucide UI pack
    "icon_scan.png": "scan",
    "icon_sliders.png": "sliders-horizontal",
    "icon_toggle.png": "toggle-right",
    "icon_command.png": "command",
    "icon_text_input.png": "text-cursor-input",
    "icon_palette.png": "palette",
    "icon_terminal.png": "terminal",
    "icon_chart.png": "chart-bar",
    "icon_chevrons.png": "chevrons-up-down",
    "icon_pointer.png": "square-mouse-pointer",
    "icon_click.png": "mouse-pointer-click",
    "icon_search.png": "search",
    "icon_copy.png": "copy",
    "icon_save.png": "save",
    "icon_refresh.png": "refresh-cw",
    "icon_trash.png": "trash",
    "icon_plus.png": "plus",
    "icon_minus.png": "minus",
    "icon_check.png": "check",
    "icon_close.png": "x",
    "icon_chevron_down.png": "chevron-down",
    "icon_chevron_right.png": "chevron-right",
    "icon_chevron_left.png": "chevron-left",
    "icon_arrow_right.png": "arrow-right",
    "icon_bell.png": "bell",
    "icon_user.png": "user",
    "icon_folder.png": "folder",
    "icon_grid.png": "layout-grid",
    "icon_sparkles.png": "sparkles",
    "icon_house.png": "house",
    "icon_eyeoff.png": "eye-off",
    "icon_warning.png": "siren",
    "icon_power.png": "power",
    "icon_plug.png": "plug",
    "icon_gamepad.png": "gamepad-2",
    "icon_mouse.png": "mouse",
    "icon_activity.png": "activity",
    "icon_gauge.png": "gauge",
    "icon_layers.png": "layers",
    "icon_list.png": "list",
    "icon_menu.png": "menu",
    "icon_star.png": "star",
    "icon_wifi.png": "wifi",
    "icon_battery.png": "battery",
    "icon_volume.png": "volume-2",
    "icon_video.png": "video",
    "icon_camera.png": "camera",
    "icon_image.png": "image",
    "icon_download.png": "download",
    "icon_upload.png": "upload",
    "icon_file.png": "file",
    "icon_map.png": "map",
    "icon_compass.png": "compass",
    "icon_navigation.png": "navigation",
    "icon_flag.png": "flag",
    "icon_key.png": "key",
    "icon_bug.png": "bug",
    "icon_flame.png": "flame",
    "icon_rocket.png": "rocket",
    "icon_wrench.png": "wrench",
    "icon_code.png": "code",
    "icon_server.png": "server",
    "icon_harddrive.png": "hard-drive",
    "icon_cloud.png": "cloud",
    "icon_type.png": "type",
    "icon_table.png": "table-of-contents",
    "icon_locate.png": "locate-fixed",
    "icon_shield2.png": "shield",
}


def fetch(item):
    asset, lucide = item
    url = BASE.format(lucide)
    with urllib.request.urlopen(url, timeout=30) as r:
        svg = r.read().decode("utf-8")
    svg = svg.replace("currentColor", "#FFFFFF")
    with tempfile.TemporaryDirectory() as td:
        src = os.path.join(td, lucide + ".svg")
        with open(src, "w") as f:
            f.write(svg)
        out = os.path.join(OUT, asset)
        subprocess.run(["rsvg-convert", "-w", "128", "-h", "128", src, "-o", out],
                       check=True)
    return asset


def main():
    os.makedirs(OUT, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
        for i, asset in enumerate(ex.map(fetch, ICONS.items()), 1):
            print(i, asset)


if __name__ == "__main__":
    main()
