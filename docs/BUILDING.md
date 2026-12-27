# Building CylinderBank

Run commands from the repository root. Examples build Sandbox; for the backend alone, set `CB_ENABLE_SANDBOX=OFF` and `BUILD_TESTING=OFF`.

## Requirements

- 64-bit host/target for native builds, CMake 3.31+, Ninja, Git.
- C++23: GCC 14.2+, Clang/Clang-cl 19+, or MSVC 19.44+. C++26 is selectable via `CB_CXX_STANDARD`.
- Vulkan 1.4 development headers and loader; `glslc` for Sandbox/integration tests. Vulkan 1.3+ hardware driver at runtime; Khronos validation layers for integration and WSI tests.
- For Windows, initialize an x64 Visual Studio developer shell. For Linux, install the appropriate Vulkan and window-system development packages or configure a compatible SDK (`VULKAN_SDK`).
- CMake finds compatible SDL3, VMA and GoogleTest packages when permitted; otherwise it fetches pinned revisions. When building SDL on Linux, install X11/Wayland development dependencies as appropriate.

Use a separate build directory per toolchain/configuration.

## Linux and Windows (x86-64)

### Presets

```sh
# Linux
cmake --preset linux-x86-64-gcc-debug
cmake --build --preset linux-x86-64-gcc-debug-build
ctest --preset linux-x86-64-gcc-debug-test
./build/linux-x86-64-gcc-debug/apps/sandbox/cylinderbank_sandbox
```

```powershell
# Windows (x64 developer shell)
cmake --preset windows-x86-64-msvc-debug
cmake --build --preset windows-x86-64-msvc-debug-build
ctest --preset windows-x86-64-msvc-debug-test
.\build\windows-x86-64-msvc-debug\apps\sandbox\cylinderbank_sandbox.exe
```

Also available:

| Platform | Compilers | Configurations |
| --- | --- | --- |
| Linux | `gcc`, `clang` | `debug`, `release`, `sanitized` |
| Windows | `msvc`, `clangcl` | `debug`, `release`; `sanitized` for MSVC |

Development presets enable Sandbox, unit/integration tests and WSI tests, using x86-64-v3 or MSVC's AVX2 policy. Run the full local matrix with `cmake -P scripts/test_all.cmake`; Windows bootstraps its developer environment automatically. See [CI.md](docs/CI.md).

### Without presets

```sh
# Linux
cmake -S . -B build/linux-release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
  -DCB_ENABLE_SANDBOX=ON -DBUILD_TESTING=ON \
  -DCB_ENABLE_VULKAN_INTEGRATION_TESTS=ON -DCB_ENABLE_VULKAN_WSI_TESTS=ON
cmake --build build/linux-release
ctest --test-dir build/linux-release --output-on-failure
```

```powershell
# Windows (x64 developer shell)
cmake -S . -B build/windows-release -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl `
  -DCB_ENABLE_SANDBOX=ON -DBUILD_TESTING=ON `
  -DCB_ENABLE_VULKAN_INTEGRATION_TESTS=ON -DCB_ENABLE_VULKAN_WSI_TESTS=ON
cmake --build build/windows-release
ctest --test-dir build/windows-release --output-on-failure
```

Substitute `clang`/`clang++` or `clang-cl` as appropriate. These configurations use generic ISA/tuning defaults. For a multi-config generator, select the generator instead of Ninja and use `--config Release` with the build command and `-C Release` with CTest.

Sandbox resides in `<build-dir>/apps/sandbox/` (plus configuration subdirectory for multi-config generators). Its `shaders/` directory is staged automatically. For a preinstalled SDL, set `SDL3_DIR` to its CMake package directory if necessary. On Windows, place any matching shared `SDL3.dll` beside the executable or on `PATH`.

## Raspberry Pi 4 (ARM64)

Build natively under 64-bit Raspberry Pi OS with the requirements above. Check `uname -m` (`aarch64`) and `vulkaninfo --summary`; ensure the V3DV hardware device meets the Vulkan baseline rather than relying on a software driver.

### Presets

```sh
cmake --preset linux-arm64-gcc-pi4-release
cmake --build --preset linux-arm64-gcc-pi4-release-build
ctest --preset linux-arm64-gcc-pi4-release-test
./build/linux-arm64-gcc-pi4-release/apps/sandbox/cylinderbank_sandbox
```

Use `-debug` for Debug. Pi 4 presets tune for Cortex-A72, use two build jobs, serialize tests, and disable automated WSI tests.

```sh
cmake -DCB_DEVICE_PROFILE=pi4 -P scripts/test_all.cmake
```

### Without presets

```sh
cmake -S . -B build/pi4 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
  -DCB_CPU_TARGET=armv8-a -DCB_CPU_TUNE=cortex-a72 \
  -DCB_ENABLE_SANDBOX=ON -DBUILD_TESTING=ON \
  -DCB_ENABLE_VULKAN_INTEGRATION_TESTS=ON -DCB_ENABLE_VULKAN_WSI_TESTS=OFF
cmake --build build/pi4 --parallel 2
ctest --test-dir build/pi4 --parallel 1 --output-on-failure
./build/pi4/apps/sandbox/cylinderbank_sandbox
```

If needed, set `VK_DRIVER_FILES` to the actual Broadcom ICD manifest to isolate hardware tests. For Wayland/WSI problems, try `SDL_VIDEO_DRIVER=x11` with an available X server.

## Steam Deck (SteamOS)

### Devkit setup

Install [SteamOS Devkit Client](https://partner.steamgames.com/doc/steamhardware/loadgames) from Steam on the development PC. On the Deck, enable Developer Mode (Settings → System), then select Settings → Developer → Pair new host. Register the Deck in the client and approve pairing. Use Add by IP if LAN discovery fails. Launch an existing Proton title once before testing Windows binaries.

### Native Linux

From a Linux x86-64 host:

```sh
cmake -S . -B build/deck-linux -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
  -DCB_CPU_TARGET=generic -DCB_CPU_TUNE=generic \
  -DCB_ENABLE_SANDBOX=ON -DBUILD_TESTING=OFF \
  -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER -DSDL_SHARED=OFF -DSDL_STATIC=ON
cmake --build build/deck-linux --target cylinderbank_sandbox

mkdir -p build/deploy/deck-native
cp build/deck-linux/apps/sandbox/cylinderbank_sandbox build/deploy/deck-native/
cp -r build/deck-linux/apps/sandbox/shaders build/deploy/deck-native/
file build/deploy/deck-native/cylinderbank_sandbox
ldd build/deploy/deck-native/cylinderbank_sandbox
readelf --version-info build/deploy/deck-native/cylinderbank_sandbox
```

Use a dedicated, clean staging directory. Static SDL does not eliminate system library dependencies. If the Deck lacks required glibc/libstdc++ versions, build against the selected [Steam Linux Runtime SDK](https://github.com/ValveSoftware/steam-runtime/) with a compatible toolchain; do not replace SteamOS system libraries.

### Windows through Proton

From an x64 Visual Studio developer shell:

```powershell
cmake -S . -B build/deck-windows -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl `
  -DCB_CPU_TARGET=generic -DCB_CPU_TUNE=generic `
  -DCB_ENABLE_SANDBOX=ON -DBUILD_TESTING=OFF `
  -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER -DSDL_SHARED=OFF -DSDL_STATIC=ON `
  -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
cmake --build build/deck-windows --target cylinderbank_sandbox

New-Item -ItemType Directory -Force build/deploy/deck-proton | Out-Null
Copy-Item build/deck-windows/apps/sandbox/cylinderbank_sandbox.exe build/deploy/deck-proton/
Copy-Item -Recurse build/deck-windows/apps/sandbox/shaders build/deploy/deck-proton/
dumpbin /dependents build/deploy/deck-proton/cylinderbank_sandbox.exe
```

Resolve any remaining private DLL/runtime imports and test locally before uploading. Do not bundle Windows Vulkan loaders or graphics drivers; Proton supplies the Windows-facing Vulkan interface.

### Upload and run

In Devkit Client → Title Upload (select absolute paths to staging folders):

| Setting | Native | Proton |
| --- | --- | --- |
| Title | `CylinderBank-Native` | `CylinderBank-Proton` |
| Local Folder | `build/deploy/deck-native` | `build/deploy/deck-proton` |
| Start Command | `./cylinderbank_sandbox` | `cylinderbank_sandbox.exe` |
| Steam Play | Off | On |
| Steam Play debug | Off | Off |

Upload and launch both Devkit Game titles from Gaming Mode. Confirm rendering, exit and relaunch. For diagnostics, run the native executable in a Desktop Mode terminal or use the Proton launch option `PROTON_LOG=1 %command%`.

## Android 17 (ARM64)

Debug/sideloading only. Tested on Android 17 (API 37); the configured minimum is API 33, compile/target SDK 35. Earlier OS versions and 16 KiB-page devices remain unverified. No Gradle or Android Studio required.

### Host setup

Install [Android CLI](https://developer.android.com/tools/agents/android-cli) (or [SDK command-line tools](https://developer.android.com/tools/sdkmanager)), JDK 17 and Python 3.11+, in addition to the general host tools and Vulkan 1.4 SDK. Accept the SDK package licenses. With legacy `sdkmanager`, use the corresponding quoted semicolon-delimited package IDs (e.g. `"ndk;28.2.13676358"`).

Windows PowerShell (adjust paths; set `VULKAN_SDK` to the host SDK root):

```powershell
$env:ANDROID_HOME = "$env:LOCALAPPDATA/Android/Sdk"
New-Item -ItemType Directory -Force $env:ANDROID_HOME | Out-Null
$env:JAVA_HOME = "C:/path/to/jdk-17"
$env:PATH = "$env:ANDROID_HOME/platform-tools;$env:JAVA_HOME/bin;$env:PATH"

android "--sdk=$env:ANDROID_HOME" sdk install cmdline-tools/latest platform-tools platforms/android-35 build-tools/35.0.0 ndk/28.2.13676358
android "--sdk=$env:ANDROID_HOME" sdk list --all

$ndk = "$env:ANDROID_HOME/ndk/28.2.13676358"
$env:CB_VULKAN_HEADERS = "$env:VULKAN_SDK/Include"
$env:CB_HOST_GLSLC = "$env:VULKAN_SDK/Bin/glslc.exe"
$env:CB_ANDROID_VULKAN_LIBRARY = "$ndk/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/lib/aarch64-linux-android/33/libvulkan.so"

& "$env:JAVA_HOME/bin/javac.exe" -version
$env:CB_ANDROID_JAVAC_VERSION = "17.0.21.1" # Replace with the recorded exact JDK version.

$env:CB_ANDROID_DEBUG_KEYSTORE = "$env:USERPROFILE/.android/cylinderbank-debug.p12"
New-Item -ItemType Directory -Force (Split-Path $env:CB_ANDROID_DEBUG_KEYSTORE) | Out-Null
if (!(Test-Path $env:CB_ANDROID_DEBUG_KEYSTORE)) {
    keytool -genkeypair -keystore $env:CB_ANDROID_DEBUG_KEYSTORE -storetype PKCS12 `
      -storepass android -keypass android -alias androiddebugkey -keyalg RSA `
      -keysize 2048 -validity 10000 -dname "CN=CylinderBank Debug"
    if ($LASTEXITCODE -ne 0) { throw "Debug key creation failed" }
}
```

Linux x86-64 host equivalents (not yet device-tested; adjust paths):

```sh
export ANDROID_HOME="$HOME/Android/Sdk" JAVA_HOME="/path/to/jdk-17"
mkdir -p "$ANDROID_HOME"
export PATH="$ANDROID_HOME/platform-tools:$JAVA_HOME/bin:$PATH"
android --sdk="$ANDROID_HOME" sdk install cmdline-tools/latest platform-tools platforms/android-35 build-tools/35.0.0 ndk/28.2.13676358

ndk="$ANDROID_HOME/ndk/28.2.13676358"
export CB_VULKAN_HEADERS="$VULKAN_SDK/include"
export CB_HOST_GLSLC="$VULKAN_SDK/bin/glslc"
export CB_ANDROID_VULKAN_LIBRARY="$ndk/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/33/libvulkan.so"
javac -version
export CB_ANDROID_JAVAC_VERSION="17.0.21.1" # Replace with the recorded exact version.
export CB_ANDROID_DEBUG_KEYSTORE="$HOME/.android/cylinderbank-debug.p12"
mkdir -p "$HOME/.android"
if [ ! -f "$CB_ANDROID_DEBUG_KEYSTORE" ]; then
  keytool -genkeypair -keystore "$CB_ANDROID_DEBUG_KEYSTORE" -storetype PKCS12 \
    -storepass android -keypass android -alias androiddebugkey -keyalg RSA \
    -keysize 2048 -validity 10000 -dname "CN=CylinderBank Debug"
fi
```

Keep the debug key outside the repository/build tree; its fixed alias/password are for local debugging only. Retain the same key for updates. The Vulkan headers and shader compiler are host tools; the Vulkan library is the NDK's target loader stub.

### Build and verify

```sh
cmake --preset android-arm64-debug
cmake --build --preset android-arm64-apk
```

For on-device validation, download a compatible ARM64 layer from [Khronos' Android binaries](https://github.com/KhronosGroup/Vulkan-ValidationLayers/releases/tag/vulkan-sdk-1.4.370.0) (1.4.370.0 tested), then configure with:

```sh
cmake --preset android-arm64-debug "-DCB_ANDROID_VALIDATION_LAYER=/path/to/arm64-v8a/libVkLayer_khronos_validation.so"
cmake --build --preset android-arm64-apk
```

This packages the layer and requires core/synchronization validation. Clear the cache entry with `-DCB_ANDROID_VALIDATION_LAYER=` to disable packaging again. Resupply optional cache overrides after `--fresh`.

The APK target builds the native libraries, compiles Java/DEX and resources, stages shaders, checks the payload/ELF and 16 KiB ZIP alignment, signs the APK and verifies its signature. Output:

```text
build/android-arm64-debug/apps/sandbox/apk/cylinderbank-sandbox-debug.apk
```

### Install and run

Enable Developer Options and USB debugging on the device, connect and approve authorization. For [wireless debugging](https://developer.android.com/tools/adb#connect-to-a-device-over-wi-fi), use `adb pair IP:pairing-port`, then `adb connect IP:connection-port` if not automatically connected. Use the actual identifier from `adb devices -l`.

PowerShell (Bash: use `device=...` and `apk=...` instead of PowerShell assignments):

```powershell
adb devices -l
$device = "DEVICE_ID"
$apk = "build/android-arm64-debug/apps/sandbox/apk/cylinderbank-sandbox-debug.apk"

adb -s "$device" shell getprop ro.build.version.sdk
adb -s "$device" shell getprop ro.product.cpu.abilist
adb -s "$device" shell getconf PAGE_SIZE
adb -s "$device" install -r "$apk"
adb -s "$device" shell am start -n com.cylinderbank.sandbox/.SandboxActivity
adb -s "$device" logcat -v threadtime -s CylinderBank SDL SDL/APP SDL/ERROR vulkan AndroidRuntime libc DEBUG
```

Check the selected GPU/API, validation status, and first frame. Exercise Home/resume, lock/unlock, rotation, split-screen, Back and relaunch. Validation errors are failures; the known compositor pre-transform warning remains deferred (strict validation reports a nonzero Sandbox exit code). The revised SDL event-watch path still needs device regression testing. Signing mismatches require the original key or an intentional uninstall/reinstall (app data is lost).
