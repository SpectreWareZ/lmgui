# LM GUI — ImGui overlay panel (Android / C++17)

Clean cyber-glass touch panel built on ImGui + OpenGL ES 3, drawn into an
overlay SurfaceView. Values are pushed to your engine through a small JNI
callback (`LmBridge`). Assets are PNGs uploaded straight to GL textures —
no image format library needed in native code.

## Layout

```
lmgui/
├── CMakeLists.txt
├── include/  lm_core.h  lm_ui.h  lm_overlay.h
├── src/      lm_core.cpp  lm_ui.cpp  lm_overlay.cpp  lm_jni.cpp
├── java/com/lm/gui/  LmNative.java  LmBridge.java  LmOverlayService.java
├── assets/   logo.png  header_bg.png  card_bg.png  notice_bg.png
│             icon_aim.png  icon_esp.png  icon_mem.png  icon_set.png
├── preview.html          ← interactive design preview (opens in browser)
└── README.md
```

## Build

```bash
# 1. ImGui (docking-free, 1.90+)
git clone --depth 1 https://github.com/ocornut/imgui third_party/imgui

# 2. Configure with the NDK toolchain (arm64-v8a shown)
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24
cmake --build build

# 3. Package liblmgui.so + assets into your app
#    assets/ → app/src/main/assets/lm/
#    build/liblmgui.so → app/src/main/jniLibs/arm64-v8a/
```

If you use Gradle + `externalNativeBuild`, point `path` at this folder and add
`/system/fonts` access works on-device; on emulators the default ImGui font is
used automatically.

## Manifest

```xml
<uses-permission android:name="android.permission.SYSTEM_ALERT_WINDOW"/>
<uses-permission android:name="android.permission.FOREGROUND_SERVICE"/>

<service
    android:name="com.lm.gui.LmOverlayService"
    android:exported="false"
    android:foregroundServiceType="specialUse">
    <property
        android:name="android.app.PROPERTY_SPECIAL_USE_FGS_SUBTYPE"
        android:value="game overlay panel"/>
</service>
```

Start it after the overlay permission is granted:

```java
startForegroundService(new Intent(this, LmOverlayService.class));
```

## Wiring your engine

`LmOverlayService` implements `LmBridge`. Each control event lands there:

```java
@Override public void onToggle(String key, boolean enabled) { Engine.setBool(key, enabled); }
@Override public void onSlider(String key, int value)       { Engine.setInt(key, value); }
@Override public void onRadio(String key, int index)        { Engine.setInt(key, index); }
```

The default model in `lm_core.cpp` uses clean placeholder keys
(`AIM::ENABLE`, `ESP::BOX`, `MEM::NO_FOG`, `MENU::ALPHA`, …). Edit
`buildDefaultModel()` to match your engine's key names, or replace it with a
JSON parser if you want external menu configs.

## Notes

- The panel is fully touch-driven: tap toggles/radios, drag sliders, drag
  empty area or scroll wheel to scroll. Input is injected with
  `ImGuiIO::AddMousePosEvent` / `AddMouseButtonEvent`, so it stays
  thread-safe against the render loop.
- Panel geometry: 392dp wide, max 600dp tall, centered, rounded 20dp,
  accent `#00E5FF`, success `#00FF66`, background `#0E1422`.
- Textures upload on the GL thread; bitmaps are decoded on the Java side
  with `BitmapFactory` and passed once via `nativeUploadBitmap`.
- All items are drawn with `ImDrawList` custom widgets (no default ImGui
  theme widgets), which is why the look stays consistent across ImGui versions.
- `preview.html` is a standalone interactive mockup of the same panel — use
  it to iterate on layout/colours before rebuilding.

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
