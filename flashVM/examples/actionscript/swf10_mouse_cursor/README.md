# SWF 10–12 · Standard cursor request

[Русский](README.ru.md) · [API](../../../doc/AVM2_MOUSE_CURSOR.md) · [Source](CursorMovie.as)

Read MouseCursor constants, select hand and ibeam, hide the cursor, and
verify that an invalid string leaves the shape unchanged. The test host
explicitly enables/disables persistent pointer support. No physical
cursor is required for this regression.

Configure with tests and `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`:

```sh
cmake --build . --target flashvm_tests_avm2_cursor
ctest -R '^flashvm_tests_avm2_cursor$' -V
```

192 cases: 4 SWF versions, 6 profiles, 2 host declarations, 2 engines,
2 ASC modes. Older profiles reject static names. SWFs are generated in a
temporary directory, no binaries enter Git.
APIs: Mouse.cursor, Mouse.hide, Mouse.supportsCursor, Mouse.supportsNativeCursor,
MouseCursor, [shared C API](../../../doc/AVM2_MOUSE_CURSOR.md).

The host registers `demo` through the [snapshot C API](../../../doc/AVM2_CURSOR_IMAGE.md).
The movie checks selection and lifetime of the name from FP10.2, rejection
in older profiles, exact `Vector.<BitmapData>` and TypeError on a bad write.

## Real SDL player

[CursorHostMovie.as](CursorHostMovie.as) checks the initial host declaration:
Both standard and native color support: X11 true, dummy false.
The source registers two frames and selects their custom name. The fixture is compiled in temporary directories
and runs the real player in both modes with no fallback.
[Run the SDL regression](../../../doc/AVM2_CURSOR_SDL.md).

## Automatic target selection

[AutoCursorMovie.as](AutoCursorMovie.as) makes a button-mode ancestor with
a plain clickable child, an opt-out button and a SimpleButton with independent
state geometry. The first click clears the hand preference; the second
detaches the subtree. The host can resolve the cursor before and after each
without manufacturing mouse motion. The logical Mouse.cursor remains auto.
[AutoCursorTextMovie.as](AutoCursorTextMovie.as) adds three text fields with
different selection/type flags; this variant requires FONTS (the test runner
registers a generated original face, not a platform font).

```sh
cmake --build . --target flashvm_tests_avm2_cursor_auto
ctest -R '^flashvm_tests_avm2_cursor_auto(_text)?$' -V
```

The [C API](../../../doc/FVM_INPUT_RESOLVE_CURSOR.md) probes finite stage
coordinates; the first movie works without FONTS, the second is registered
only with the FONTS profile. ASC builds both optimization variants; each
runs interpreted and native JIT when available. Expected trace:
`ready auto true`, `click auto` twice, or `text auto true` for text.
Neither test creates an OS cursor; the SDL adapter independently consumes
the same enum. No device or historical precedence claim.
