# Building LMGUI

## Recommended: GitHub Actions (no local NDK)

Push to `main` (or run **Actions → build → Run workflow**). The workflow
`.github/workflows/build.yml` runs on GitHub's `ubuntu-latest` runner:

1. Installs `platforms;android-36`, `build-tools;36.0.0`, `ndk;28.2.13676358`.
2. Reads `versionName` from `app/src/main/AndroidManifest.xml`.
3. Runs `build_ci.sh`:
   - `liblmgui.so` (C++17 + ImGui + EGL/GLES3, NDK clang `-static-libstdc++`)
   - Java classes via `javac`/`d8`, assets via `aapt2`
   - signs with `secrets.KEYSTORE_B64` (fallback `ci/lmgui.jks`)
4. Publishes/updates the single **Release** `latest` with:
   - `LMGUI-v<version>.apk` (previous APK asset removed/replaced)
   - `libmain.so`

There are no per-build release numbers; the `latest` tag is moved to each
successful `main` build.

Large binaries are never committed to git (`*.apk`, `*.so`, `obj/`, etc. are in
`.gitignore`); they live in GitHub Releases. Download the APK from the [latest release](https://github.com/SpectreWareZ/lmgui/releases/tag/latest) or the `lmgui-build` artifact.

## Local build fallback (Termux + proot Ubuntu)

Only needed for debugging without CI. The original command chain is
`build_all.sh`; it expects the NDK inside the proot Ubuntu container and writes
the APK to `/storage/emulated/0/Download/`.

**Important link rule:** standalone `liblmgui.so` must be linked by the project
NDK toolchain with `-static-libstdc++` so `DT_NEEDED` contains `libc.so`,
`libm.so`, `libdl.so`. A hand-rolled `-nostdlib++` link that drops them makes the
app die as soon as `System.loadLibrary("lmgui")` runs.

## CMake build (native library only)

```bash
git clone --depth 1 https://github.com/ocornut/imgui third_party/imgui
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24
cmake --build build
```

Blocks are JNI-side only; package `build/liblmgui.so` + `app/src/main/assets/lm/`
into the APK.

## Crash diagnostics

`MainActivity`/`Diag` write breadcrumbs to
`/storage/emulated/0/Android/media/com.lm.gui/lmgui/lmgui_diag.txt` and native
signal crashes to `lmgui_crash.txt` in the same folder.

## Icon generator

`python3 tools/gen_icons.py` fetches the chosen Lucide SVGs (the same icon
source WindUI uses via Footagesus/Icons), recolours them white and renders
128px PNGs into `app/src/main/assets/lm/`. Add or remove a line in the ICONS
map to change the pack (network + `rsvg-convert` required).
