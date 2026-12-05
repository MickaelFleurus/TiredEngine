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

- Going to the background destroys the window surface; the Vulkan surface and swapchain are not recreated on return yet.
- Input is keyboard only. Touches arrive as mouse events, but the game does not use them.
- The editor and debug UI are off on Android.
