# Portable C90 gesture host

[Русский](README.ru.md) · [API](../../../doc/AVM2_GESTURE_EVENTS.md) · [AS3 source movie](../../actionscript/swf10_host_gestures/README.md)

[main.c](main.c) initializes an owner VM and selects FP10.1, declares three generated gesture capabilities and injects six known samples. Explicit injection is independent of the declarations and requested Multitouch mode.

```sh
cmake --build . --target flashvm_examples_embedding_host_gestures_main
./flashvm_examples_embedding_host_gestures_main
./flashvm_examples_embedding_host_gestures_main --queued
./flashvm_examples_embedding_host_gestures_main /path/to/HostGestureMovie.swf
./flashvm_examples_embedding_host_gestures_main --queued /path/to/HostGestureMovie.swf
```

Generate the movie from the AS3 source with the existing ASC runner/export option; do not commit it. The no-file variants verify explicit rejection when no active movie exists. The movie variants print guest traces followed by the C status (0 on success).

Call only on the owning VM thread. The OS/DisVM adapter recognizes gestures and supplies finite stage positions and normalized AS3 values. The queue copies each record by value. No device libraries and no AS3-to-host access policy are added by this example.
