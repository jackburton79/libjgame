# libjgame on Android

This folder is an Android project (Gradle) that builds a libjgame game into an
APK. You don't need to copy or change it: the settings are in two files of the
game.

## What the game needs

1. **`main()` in a file that includes `<jgame/Main.h>`**.

2. **A `CMakeLists.txt` at its top** that, on Android, makes a shared library
   called `main` instead of the executable, linked with `jgame`:

   ```cmake
   cmake_minimum_required(VERSION 3.16)
   project(mygame LANGUAGES CXX)
   add_subdirectory(libjgame)
   if(ANDROID)
       set(TARGET main)
       add_library(main SHARED ${SOURCES})
   else()
       set(TARGET mygame)
       add_executable(mygame ${SOURCES})
   endif()
   target_link_libraries(${TARGET} PRIVATE jgame)
   ```

3. **A `jgame-android.properties` at its top**, next to the `CMakeLists.txt`:

   ```properties
   # Required
   applicationId=com.example.mygame
   appName=My Game
   # Optional (the defaults are shown)
   versionCode=1
   versionName=1.0
   # landscape, sensorLandscape, portrait, sensorPortrait, fullSensor...
   orientation=sensorLandscape
   minSdk=21
   abis=armeabi-v7a arm64-v8a x86_64
   # Definitions for the game's CMake
   cmakeArguments=
   # Folders of the game (relative to its top) with the files to put in the APK
   # and with the Android resources, such as the icon (mipmap-*/ic_launcher.png)
   assets=
   res=
   ```

## Building

You need Java 17 and the Android SDK with the NDK. Android Studio installs both
the SDK and the NDK; without it, use `sdkmanager`:

```sh
sdkmanager "platforms;android-35" "build-tools;35.0.0" "ndk;27.2.12479018" "cmake;3.22.1"
```

Set `ANDROID_HOME` to the folder of the SDK. Then:

```sh
cd libjgame/android
./get-sdl.sh                 # downloads SDL2, only the first time
./gradlew assembleDebug      # app/build/outputs/apk/debug/app-debug.apk
./gradlew installDebug       # installs it on the connected phone
```

This works if libjgame is a submodule at the top of the game's repository.
Otherwise add `-Pjgame.game=/path/to/mygame`.

`./gradlew assembleRelease` signs the APK with the debug key. To publish the game,
set your own key in `app/build.gradle` (`signingConfigs`).

## Notes for the game

- Call `TouchControls::UseDefaultLayout()` at the start and
  `TouchControls::Draw()` in each frame, to play without a keyboard.
- The Back key is `Keyboard::KEY_ESCAPE`.
- Pause and save when `Events::WentToBackground()` is true: Android may close
  the game without warning.
- Write files only in `Platform::UserDataDirectory()`.
- `FileStream` can't read the files in the APK: use `SDL_RWFromFile()`, or embed
  the data in the program.
