# Explicit host gesture delivery

[Русский](README.ru.md) · [Gesture event API](../../../doc/AVM2_GESTURE_EVENTS.md)

[HostGestureMovie.as](HostGestureMovie.as) registers the six recognized-event types on a scaled, translated Sprite. The C++ regression host declares pan/zoom/press-and-tap support, proves the capability vector is an independent typed snapshot, injects all six samples explicitly, then checks stage/target coordinates, neutral transform fields, bubbling, stable tap coordinates, invalid arguments, copied FIFO, queue limits and GC.

From a configured build directory with `FVM_RUFFLE_ASC_ROOT`:

```sh
cmake --build . --target flashvm_tests_avm2_host_gestures
ctest -V -R '^flashvm_tests_avm2_host_gestures(_swf9)?$'
```

The runner builds movies only in its temporary build workspace. [Expected trace](HostGestureMovie.trace.txt). Both execution modes are exercised, with direct and queued delivery. No device or platform SDK is needed; hardware routing and recognition are not part of this test.

[Portable C example](../../embedding/host_gestures/README.md) · [Gesture host C API](../../../include/flashvm/gesture_event.h).
