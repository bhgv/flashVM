# Two interleaved AS3 TouchEvent contacts

[Русский](README.ru.md) · [API](../../../doc/AVM2_TOUCH_EVENT.md) · [Source](TouchMovie.as) · [Trace](TouchMovie.trace.txt)

The movie creates two colored sprites, one scaled by two. It first
checks constructor defaults, class reflection, clone and synthetic
coordinates, then installs listeners for actual host contact IDs.
No hardware device is needed for the source regression.

With tests enabled and the existing pinned ASC checkout specified via
`-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`, run in the build directory:

```sh
cmake --build . --target flashvm_tests_avm2_touch
ctest -R '^flashvm_tests_avm2_touch(_swf9)?$' -V
```

The host sends contacts 11 and 22 to different targets and checks
transformed local/stage coordinates, bubbling, the original mouse
position, NaN sensor data and actual native entries without fallback.
SWF 9 and old name profiles are rejected before execution. Without ASC
the source test explicitly skips (77). Generated SWFs are temporary.

APIs: TouchEvent, Event, Sprite, addEventListener, dispatchEvent,
updateAfterEvent, getDefinitionByName; [C90 host](../../embedding/touch_input/README.md).
