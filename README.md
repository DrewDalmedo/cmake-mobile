# cmake-mobile

A small [SDL3](https://libsdl.org) app that builds for **Windows, iOS and Android**
from one `CMakeLists.txt` and one C source file.

The app shows a few bouncing boxes. Tap or click to add more.

| | Windows | iOS | Android |
|---|---|---|---|
| You run | `cmake --preset windows` | `cmake --preset ios` | `./gradlew assembleDebug` (Gradle runs CMake) |
| CMake builds | `HelloSDL.exe` | `HelloSDL.app` | `libmain.so` and `libSDL3.so` |
| SDL is linked | statically | statically | as a shared library |

## Layout

```
CMakeLists.txt        the build, shared by every platform
CMakePresets.json     ready-made configurations for Windows and iOS
src/main.c            the whole app
external/SDL/         SDL 3.4 source (git submodule)
ios/Info.plist.in     iOS app metadata
android/              Gradle project that packages the CMake build into an APK
```

## Getting the code

SDL is a git submodule, so clone with:

```sh
git clone --recurse-submodules --shallow-submodules https://github.com/DrewDalmedo/cmake-mobile.git
```

If you already cloned without it, run `git submodule update --init --depth 1`.

## Windows

Needs Visual Studio with the "Desktop development with C++" workload, and CMake
3.22 or newer. Visual Studio's own CMake works if you run the commands from a
"Developer PowerShell for VS" prompt.

```bat
cmake --preset windows
cmake --build --preset windows
build\windows\Release\HelloSDL.exe
```

You can also open the folder in Visual Studio, which reads `CMakePresets.json` itself.

To cross-compile from Linux or macOS instead, install MinGW-w64 and Ninja, then:

```sh
cmake --preset windows-mingw
cmake --build --preset windows-mingw    # build/windows-mingw/HelloSDL.exe
```

## iOS

Needs a Mac with Xcode, and CMake 3.22 or newer (`brew install cmake`).

```sh
cmake --preset ios                      # generates build/ios/HelloSDL.xcodeproj
cmake --build --preset ios-simulator    # build/ios/Debug-iphonesimulator/HelloSDL.app
```

To run it, open `build/ios/HelloSDL.xcodeproj` in Xcode, choose the `HelloSDL`
scheme and a simulator, and press Run. Or from the command line, with a
simulator already booted:

```sh
xcrun simctl install booted build/ios/Debug-iphonesimulator/HelloSDL.app
xcrun simctl launch booted com.example.hellosdl
```

Building for a real device needs code signing. Pass your Apple Developer Team ID
when configuring:

```sh
cmake --preset ios -DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM=ABCDE12345
cmake --build --preset ios-device       # build/ios/Release-iphoneos/HelloSDL.app
```

## Android

Needs JDK 17 or newer and the Android SDK. Android Studio provides both. Gradle
downloads the NDK and CMake it needs by itself.

```sh
cd android
./gradlew assembleDebug    # app/build/outputs/apk/debug/app-debug.apk
./gradlew installDebug     # build and install on a connected device or emulator
```

You can also open the `android/` folder in Android Studio and press Run.

On the command line Gradle finds the SDK through the `ANDROID_HOME` environment
variable, or through an `android/local.properties` file containing
`sdk.dir=/path/to/Android/sdk`.

If the app closes by itself: SDL closes the app whenever Android re-creates its
activity. `AndroidManifest.xml` lists the configuration changes that should not
cause that (rotation, resizing, dark mode and so on), but a few system changes
cannot be listed, such as switching between gesture and button navigation. It
can also happen in the first seconds after an emulator boots. Opening the app
again starts it fresh.

## How it works

**One build description.** `CMakeLists.txt` adds SDL with `add_subdirectory`, so
SDL is compiled by the same toolchain as the app. The only per-platform decision
is what kind of binary to make:

- Windows: `add_executable(... WIN32)` produces a windowed `.exe`.
- iOS: `add_executable(... MACOSX_BUNDLE)` produces a `.app` bundle. The preset
  sets `CMAKE_SYSTEM_NAME=iOS` and uses the Xcode generator, which handles
  simulator and device builds from the same project.
- Android: there is no executable. `add_library(... SHARED)` produces
  `libmain.so`, which SDL's Java activity loads at startup.

**No `main()`.** `src/main.c` uses SDL's
[main callbacks](https://wiki.libsdl.org/SDL3/README-main-functions): SDL owns
the event loop and calls `SDL_AppInit`, `SDL_AppEvent`, `SDL_AppIterate` and
`SDL_AppQuit`. That suits iOS and Android, where the OS drives the loop, and it
is why the source has no `#ifdef`s.

**Gradle is only the packager.** An Android app needs a Java entry point and an
APK. `android/app/build.gradle.kts` points `externalNativeBuild` at the
top-level `CMakeLists.txt` and compiles SDL's Java glue straight from
`external/SDL`, so the Java and native halves of SDL always match.

## Making it yours

- **App ID.** Replace `com.example.hellosdl` in `CMakeLists.txt` (iOS),
  `android/app/build.gradle.kts` (two places), the package of
  `MainActivity.java` and its directory, and `SDL_SetAppMetadata` in `src/main.c`.
- **App name.** `Hello SDL` appears in `CMakeLists.txt`,
  `android/app/src/main/res/values/strings.xml` and `src/main.c`.
- **More source files.** Add them to `APP_SOURCES` in `CMakeLists.txt`.
- **A newer SDL.** Check out another release tag in the submodule and commit it:

  ```sh
  cd external/SDL
  git fetch --depth 1 origin tag release-3.4.22
  git checkout release-3.4.22
  ```

## Continuous integration

`.github/workflows/build.yml` builds all three platforms on every push and
uploads the Windows `.exe` and the Android debug APK as artifacts.
