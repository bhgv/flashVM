# SWF 10 · AS3 gesture events

[Русский](README.ru.md) · [API](../../../doc/AVM2_GESTURE_EVENTS.md) ·
[Source](GestureMovie.as) · [Trace](GestureMovie.trace.txt)

The movie uses native gesture constructors and constants, checks
inheritance and independent field writes after cloning, and dispatches
a second-point event from a translated MovieClip to its parent. Stage
coordinates reflect the MovieClip translation; updateAfterEvent is called.
The movie uses native classes, not guest replacements.

Configure tests with `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`.
In the build directory:

```sh
cmake --build . --target flashvm_tests_avm2_gesture_events
ctest -R '^flashvm_tests_avm2_gesture_events(_swf9)?$' -V
```

Covers optimized and unoptimized ASC, two SWF containers, earlier-profile
exclusion, interpreter, native JIT without fallback when available, and GC.
Without ASC: explicit skip 77. SWF/ABC stay in the build tree. This is not
a physical recognizer test.
