# SWF 10 · Host-declared Multitouch capability and input mode

[Русский](README.ru.md) · [API](../../../doc/AVM2_MULTITOUCH.md) ·
[Source](MultitouchMovie.as) · [Expected trace](MultitouchMovie.trace.txt)

The movie reads the default mode and host capabilities, writes the mode
through both static and reflected class references and checks invalid and
read-only writes. The pinned ASC stub has inputMode and constants but
lacks the capability getters; these are exercised through the reflected
class, not replaced by mock ActionScript properties.

Configure with tests and the pinned ASC checkout using
`-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`. In the build directory:

```sh
cmake --build . --target flashvm_tests_avm2_multitouch
ctest -R '^flashvm_tests_avm2_multitouch(_swf9)?$' -V
```

The test compiles the source twice (optimized and unoptimized) and
wraps it as SWF 10 or SWF 9. Two independent contexts start at 0/gesture
and 5/touchPoint; the traces must reflect their independent state. It
requires real native JIT entries without fallback when JIT is available.
Missing ASC is an explicit skip (77). Keep generated SWF and ABC files
only in the build tree. No physical input device is required.

APIs: Multitouch, MultitouchInputMode, getDefinitionByName,
fvm_input_set/get_max_touch_points, fvm_input_set/get_multitouch_mode.
See the [C90 host](../../embedding/touch_input/README.md).
