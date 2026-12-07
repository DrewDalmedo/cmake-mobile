plugins {
    id("com.android.application")
}

android {
    // Keep this in sync with APP_BUNDLE_ID in the top-level CMakeLists.txt.
    namespace = "com.example.hellosdl"

    // SDK and NDK versions match the Android project template that ships with
    // the SDL release in external/SDL.
    compileSdk = 35
    ndkVersion = "28.2.13676358"

    defaultConfig {
        applicationId = "com.example.hellosdl"
        minSdk = 21
        targetSdk = 35
        versionCode = 1
        versionName = "1.0.0"

        ndk {
            // arm64-v8a covers phones and tablets, x86_64 the emulator.
            // Add "armeabi-v7a" to support old 32-bit devices.
            abiFilters += listOf("arm64-v8a", "x86_64")
        }
    }

    // The native half of the app: the same CMake project every other platform
    // uses. Gradle runs it once per ABI with the NDK's toolchain file.
    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
        }
    }

    // The Java half of SDL (SDLActivity and friends) has to match the native
    // library exactly, so compile it straight from the SDL checkout rather
    // than keeping a copy in this project.
    sourceSets {
        getByName("main") {
            java.directories += "../../external/SDL/android-project/app/src/main/java"
        }
    }
}
