# Mini Game Engine

A small, modern **C++20** game engine.

I am just trying something.
## Android

The `android/` folder is a Gradle project that builds the game as `libmain.so` and runs it through SDL's Android activity.

### Requirements

- Android Studio with SDK platform 35, NDK `28.2.13676358` and CMake `3.31.6` (SDK Manager, SDK Tools tab, "Show Package Details").
- The desktop requirements on your computer: CMake and the Vulkan SDK. Atlases and shaders are built on the computer before each Android build, because TiredPacker and `glslc` cannot run on the phone.
- A device with Vulkan 1.3 and Android 13 or newer (API 33).

### Building

Open `android/` in Android Studio and run the `app` configuration, or from a terminal:

```sh
cd android
./gradlew installDebug
```

The first build fetches every dependency once per ABI (arm64-v8a for devices, x86_64 for the emulator), so it takes a while.

If Android Studio cannot find `cmake` or `glslc` on your computer, it is usually because it does not see your shell's `PATH`. Point it at CMake in `~/.gradle/gradle.properties`:

```properties
tired.hostCmake=/opt/homebrew/bin/cmake
```

and make sure `VULKAN_SDK` is set for apps launched from the Dock, or start Android Studio from a terminal.

### How assets get to the phone

`packageHostAssets` configures a host build with `-DTIRED_ASSETS_ONLY=ON` in `android/build/host-assets` and builds the `GameAssets` target: atlases, compiled shaders, the engine and game assets, and `asset_manifest.txt`, which lists every file with a build stamp. That folder becomes the APK's assets.

On launch the engine copies the files listed in the manifest to the app's internal storage and loads them from there, so the rest of the engine reads files the same way as on desktop. The copy happens again only when the stamp changes.

### Not done yet

- The game stops updating and rendering in the background, but Android destroys the window surface there, and the Vulkan surface and swapchain are not recreated on return yet.
- Input is keyboard only. Touches arrive as mouse events, but the game does not use them.
- The editor and debug UI are off on Android.

## iOS

iOS uses the same Vulkan code through MoltenVK, linked statically from the Vulkan SDK's `iOS/lib/MoltenVK.xcframework`. SDL is linked statically, and the assets are copied into the app bundle, where the engine reads them like on desktop.

### Requirements

- A Mac with Xcode, CMake 3.28 or newer and the Vulkan SDK, with `VULKAN_SDK` pointing to its `macOS` folder (the SDK's `setup-env.sh` sets it).
- An Apple developer team ID for signing. A free personal team works for your own devices; Xcode shows the ID under Settings, Accounts.
- An iPhone or iPad with iOS 16 or newer.

### Building

```sh
ios/build.sh YOURTEAMID
open build-ios/Game_Angine.xcodeproj
```

The script builds the assets on the Mac with `-DTIRED_ASSETS_ONLY=ON` into `build-ios-assets/assets`, then generates the Xcode project in `build-ios`. In Xcode, pick the `BreakoutExclamationMark` scheme and your device, then Run. Running `ios/build.sh` again after changing assets is enough; Xcode copies them into the app on the next build.

If MoltenVK is somewhere else, pass `-DTIRED_MOLTENVK_XCFRAMEWORK=/path/to/MoltenVK.xcframework` when generating.

### Not done yet

- The game renders at one pixel per point, so it looks soft on Retina screens.
- Input is keyboard only, as on Android.
- The editor and debug UI are off.
