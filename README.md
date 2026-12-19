# LM GUI — ImGui overlay panel (Android / C++17)

Clean monochrome touch panel built on ImGui + OpenGL ES 3, drawn into an
overlay SurfaceView. Values are pushed to the host through a small JNI
callback (`LmBridge`). All widgets are custom `ImDrawList` primitives; icon
assets are PNGs uploaded straight to GL textures (with mipmaps).

## Layout

```
lmgui/
├── app/                    Android app (manifest, resources, assets, MainActivity/Diag)
├── java/                   LmNative, LmBridge, LmOverlayService
├── include/                lm_core.h  lm_ui.h  lm_overlay.h  net_client.h  esp_draw.h
├── src/                    lm_core.cpp  lm_ui.cpp  lm_overlay.cpp  lm_jni.cpp  ...
├── docs/                   BUILDING.md  CHANGELOG.md  preview.html
├── tools/                  gen_icons.py
├── ingame/                 experimental in-game variant (not part of the app build)
├── ci/                     fallback keystore for CI
├── third_party/imgui/      ImGui 1.91.5
├── build_all.sh            local proot build (fallback)
├── build_ci.sh             GitHub Actions build script
└── CMakeLists.txt
```

Canonical assets: `app/src/main/assets/lm/` (logo/backgrounds + 86 Lucide
icons, same icon source WindUI uses via Footagesus/Icons; regenerate with
`tools/gen_icons.py`). Licenses are in `docs/licenses/`.

![Icon pack](docs/icons-preview.png)

## Build & releases

**Preferred:** push to `main`; GitHub Actions builds on GitHub's runner and
publishes/updates the single Release **`latest`** containing
`LMGUI-v<version>.apk` and `libmain.so` (the previous APK asset is replaced,
no per-build release numbers). Large binaries stay in Releases/artifacts,
never in git.

See [docs/BUILDING.md](docs/BUILDING.md) for the CI steps, local fallback
(proot Ubuntu NDK 28.2) and crash diagnostics. History is in
[docs/CHANGELOG.md](docs/CHANGELOG.md); the standalone mockup is
[docs/preview.html](docs/preview.html).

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

Start the overlay after the permission is granted:

```java
startForegroundService(new Intent(this, LmOverlayService.class));
```

## Wiring the engine

`LmOverlayService` implements `LmBridge`; each control event lands there:

```java
@Override public void onToggle(String key, boolean enabled) { Engine.setBool(key, enabled); }
@Override public void onSlider(String key, int value)       { Engine.setInt(key, value); }
@Override public void onRadio(String key, int index)        { Engine.setInt(key, index); }
```

The default model in `src/lm_core.cpp` uses keys such as `AIM::ENABLE`,
`ESP::BOX`, `HUD::FPS`, `MENU::ALPHA`. Edit `buildDefaultModel()` to match the
host, or replace it with a JSON loader.

## Notes

- Touch-driven: tap toggles/radios, drag sliders, drag empty area/wheel to
  scroll. Input is injected through `ImGuiIO::AddMousePosEvent` /
  `AddMouseButtonEvent`.
- Text: Roboto rasterised at every integer 8–38px, pixel-snapped to whole
  pixels. Icons: Lucide 128px white, mipmapped/trilinear in GL.
- Layout: vertical Lucide icon rail (COMBAT/VISUALS/HUD/STYLE/SETTINGS),
  lime default theme in the RYZO style, flat cards, square checkbox toggles,
  accent-pill section headers and filled accent buttons.
- Themes: `MENU::THEME` switches between Lime, Ice, Emerald, Violet, Sunset,
  Rose, Gold and Mono; `MENU::ACCENT_CUSTOM` + RGB sliders override the accent.
- Background: layered aurora, thin drifting light lines, floating particles,
  parallax, ambient glow and glass depth; capped by `MENU::BG_QUALITY` and
  `MENU::ANIM_QUALITY` (no blur pass, no per-frame allocation).
- Settings: Window Transparency, UI Scale, theme, custom accent, effects
  quality, Save/Load Theme Preset (stored in app internal files).
- Status bar: pulsing FPS block + sparkline, LINK/MOD status indicators.
- `docs/preview.html` is a self-contained interactive mockup of the panel.
