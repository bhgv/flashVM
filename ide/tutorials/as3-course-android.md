# Course APK on Android

![ProgressDemo.swf → APK · arm64 → adb](images/as3-course-android.svg)

First verify ProgressDemo on the computer. Build the FlashVM/SDL2 native host for Android ARM64. The repo packager accepts the compiled ProgressDemo.swf via `--course-movie`. Set up the SDK, NDK, Java and Build Tools using the Android player guide. Use a test keystore for local builds.

Run `adb install -r PATH.apk`. Pick as3-course.swf in Interpreter mode. Tap the dark panel, check five steps and reset, return after Home, and exit the movie with Back. Repeat in JIT mode. Use logcat and record device model, ABI and mode if it fails.

**Exercise.** Change the bar color and rebuild SWF and APK with the same test key. Verify the update. The course APK is for local testing. Distribution needs its own application and release configuration.

[AS3 course](../as3/course/README.md) · [Reference](../../flashVM/frontend/android/README.md) · [`ProgressDemo.as3`](../as3/course/ProgressDemo.as3)
