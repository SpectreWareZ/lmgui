# LMGUI — Changelog

All notable changes, newest last.

## v1.1 — cleaner, draggable, resizable, hardened

- Cleaner visual system: compact 62dp header with logo + LIVE pill, segmented
  tab strip, flat cards with hairline borders, muted palette (`#0B101B` panel,
  `#00E5FF` accent), smooth toggle animation, thin sliders with accent dot.
- Draggable panel: drag anywhere on the header. Clamped to the display bounds.
- Resizable panel: drag the bottom-right corner grip (30dp hit area, diagonal
  lines indicator). Min 300x340dp, max display minus margins.
- Stability: EGL/ImGui init failures fail closed and release resources; render
  loop frame-paced to 60 fps, handles window-size changes and swap errors;
  texture uploads bounded (<=8192px), event queue capped at 256; JNI callbacks
  attach the render thread and cache method IDs; stop/start is idempotent and
  joins the render thread before releasing the window; signal handler writes
  crash breadcrumbs to the diagnostics fd.
- LmNative API change: `nativeUploadPixels(String name, int w, int h, int[] argb)`
  replaces the old AndroidBitmap path (no libjnigraphics dependency).

## v1.2 — hide to floating logo + FPS, smoother drag

- Header now has a round hide button (minus glyph) at the far right; tapping
  it collapses the panel into a draggable floating widget: circular LM logo
  with the live FPS pill beside it. Tap the widget to reopen the panel; drag
  it to reposition (position is clamped to the screen).
- Drag/resize switched from accumulating MouseDelta to absolute grab-offset
  tracking (panelPos/size = MousePos - grabOffset), eliminating drift and
  jitter while moving the panel.
- Overlay pacing fixed: EGL swap interval 1 handles vblank sync alone, the
  redundant fixed-sleep loop that caused missed-vblank stutter is removed.

## v1.3 — monochrome theme + floating logo tap fix

- Full black & white theme: near-black panel (#0A0A0B), graphite cards, white
  accents/active pills/toggles, white-on-black monochrome logo, header, icons
  and sliders regenerated as grayscale PNGs. Selected radio options invert
  (white fill, dark text); ON toggles use a white track with a dark knob.
- Fixed: tapping the floating logo after hiding the UI did not reopen the
  panel. The tap detector was accumulating MouseDelta including the jump from
  the hide button to the logo; it now measures absolute press-to-release
  distance, uses absolute grab-offset dragging, and ignores the tail of the
  click that triggered hiding (hiddenArm_) so a quick release cannot toggle
  the panel back open accidentally.

## v2.1 — game/version header + real HUD (standalone app only)

- Header: `LM PRO 2.1.0` + `WORLD WAR HEROES 1.58.0` (auto-shrinks to clear LIVE/lock/hide).
- New HUD tab: Game FPS (needs the module-side frame info; shows `--` otherwise),
  live enemy count from ESP frames, crosshair, version watermark, aim FOV ring.
- Settings that actually work: UI Scale (70-130%), Panel Opacity (40-100%),
  Lock Panel, Reset All Settings button.
- Bridge: 16 ms poll, 4 Hz reconnect in one sleep, reused ESP snapshot buffer,
  footer shows BRIDGE OFFLINE when the module socket is not connected.
- Removed placeholder menu entries (recoil, no fog/shake, theme, sound).
- Manifest: versionCode 9, versionName 2.1.0. Build output: `LMGUI-v2.1.apk`
  (Download + `/storage/emulated/0/LMGUI/`).

## v2.1.2 — crash diagnostics + build note

- Added breadcrumbs in `MainActivity`/`Diag` writing to
  `/storage/emulated/0/Android/media/com.lm.gui/lmgui/lmgui_diag.txt` and a native
  crash fd (`lmgui_crash.txt`) instead of relying on logcat.
- Build note: standalone `liblmgui.so` must be linked with the project's NDK
  toolchain (`-static-libstdc++`, gives `libc.so`, `libm.so`, `libdl.so` in
  DT_NEEDED). A custom link that dropped those erases the app on `System.loadLibrary`.

## v2.2.0 — sharp text/icons + icon pack

- Text: font atlas now rasterises Roboto at every integer 8-38px with
  Oversample=1/PixelSnap, and `label()`/`textSize()` snap to those exact sizes
  and round positions to whole pixels (no subpixel blur/resampling).
- Icons: regenerated all tab/section icons as 256px 4x-supersampled white PNGs;
  overlay uploads use mipmaps + trilinear minification. Added 14 new icons:
  target, crosshair, eye, hud, lock, info, radar, shield, health, speed, box,
  line, dist, skull. Tabs, section headers and control cards now each carry an
  icon from the set.
- Generator: `tools/gen_icons.py`. Java hosts load the expanded asset list.
