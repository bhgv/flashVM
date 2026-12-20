# ActionScript 3 with FlashVM

[Русский](README.ru.md) · [IDE guide](../README.md) · [First steps](../../../README-FIRSTSTEPS.en.md)

Start with a single trace message. The course then builds a clickable progress bar
and takes it from source to a desktop window and an Android test APK.
Read the lessons in order, do each exercise, and compare the expected behavior.
The installed IDE shows them under **Help → Tutorials → ActionScript 3 course**.

| Lesson | Sample | Reference |
| --- | --- | --- |
| [First launch](../../tutorials/as3-course-first.md) | — | [Details](../README.md) |
| [Values and conditions](../../tutorials/as3-course-values.md) | [`Hello.as3`](Hello.as3) | [Details](../../../compiler/as3/README.md) |
| [Functions and loops](../../tutorials/as3-course-functions.md) | [`Steps.as3`](Steps.as3) | [Details](../../COMPILER-SERVICE.md) |
| [Classes and events](../../tutorials/as3-course-objects.md) | [`ProgressDemo.as3`](ProgressDemo.as3) | [Details](../../dis/examples/as3-inheritance/README.md) |
| [Debugging](../../tutorials/as3-course-debug.md) | [`ProgressDemo.as3`](ProgressDemo.as3) | [Details](../README.md) |
| [Desktop build](../../tutorials/as3-course-desktop.md) | [`build.b`](build.b) | [Details](../../../flashVM/README.md) |
| [APK and device tests](../../tutorials/as3-course-android.md) | [`ProgressDemo.as3`](ProgressDemo.as3) | [Details](../../../flashVM/frontend/android/README.md) |
| [Capstone](../../tutorials/as3-course-practice.md) | — | [Details](../../../flashVM/doc/SWF9_COMPLETION.md) |

Open `model/nextStep.as3` alongside `ProgressDemo.as3` in the IDE. [Model example](model/nextStep.as3)

## Build the samples on Linux

The [first steps](../../../README-FIRSTSTEPS.en.md) build the pair and its
native compiler with `./build-workspace.sh --projects desktop-ide`.
Run the following from the repository root with the default build paths.
The compile step stages copies into a fresh directory, so the build keeps
your sources and previous SWFs intact.

```sh
runtime="$(pwd)/build/workspace/disvm-runtime"
course="$(mktemp -d)"
cp ide/as3/course/*.as3 "$runtime"/*.dis "$course/"
cp -R ide/as3/course/model "$course/"
"$runtime/own-limbo/limbo_dis" -I"$runtime/include/limbo" \
  -o "$course/course.dis" "$PWD/ide/as3/course/build.b"
(cd "$course" && "$runtime/disvm" --native-spawn --no-jit course.dis)
printf '%s\n' "$course"
```

The compiler runs under DisVM. Its `--no-jit` setting governs the build process.
Playback mode is selected separately in FlashVM. Use the native SDL standalone
`flashvm_player` from your build, for example
`build/workspace/vm/frontend/flashvm_player --no-jit "$course/ProgressDemo.swf"`.
Run the same SWF with `--jit`. For text examples, Test Movie in the IDE exposes
`trace` directly. Expected values are 32.5 for Hello and 2 then about 0.6667 for Steps.

On Windows or macOS use the native player for that OS when available. Start
from the repository's [player build notes](../../../flashVM/doc/PLAYER_TEST_BUILDS.md).
These examples use the common SWF format. The tested host for this course is Linux.

## Bundle the same SWF on Android

Follow [Android ARM64 setup](../../../flashVM/frontend/android/README.md)
through the NDK build and test signing configuration. Add
`--course-movie "$course/ProgressDemo.swf"` to the documented
`build_apk.py` command. Choose a separate APK output name. After installing it
with ADB, the test menu offers `as3-course.swf` in both modes. Keep the same
test keystore for upgrades. The device checklist is in the Android lesson.

## Further practice

- Start from the [document class that overrides a base method](../../dis/examples/as3-inheritance/README.md). Predict a call through the base type. Then substitute another implementation of the same interface.
- Move behavior from a constructor to an authored frame with a matching [SWLP plan](../../../flashVM/tests/fixtures/avm2/project/StatefulDocument.swlp). `addFrameScript` uses zero-based frame indices, while `gotoAndStop(1)` uses a one-based frame number. [Compiler service](../../COMPILER-SERVICE.md)
- Compare `--stats` on the same SWF in both execution modes. Measure frame rate and input delay and remove repeated work from frame handlers. Then explore the project's workers and ownership rules. [FlashVM asynchronous tasks](../../../flashVM/doc/ASINC_RUN.md)
