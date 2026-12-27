# SWF 11–12 · MouseCursorData

[Русский](README.ru.md) · [API](../../../doc/AVM2_CURSOR_DATA.md) · [Source](CursorDataMovie.as)

Create two 2×2 BitmapData images, fill `Vector.<BitmapData>`,
set hotspot (1,0) and rate 12.5. Register through Mouse.registerCursor
and select the name through Mouse.cursor. Modify the first BitmapData,
dispose the second and clear the vector: the registered pixels are
independent. No native cursor display is required.

```sh
cmake --build . --target flashvm_tests_avm2_cursor_data
ctest -R '^flashvm_tests_avm2_cursor_data$' -V
```

Configure `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`. The test builds
SWF 9–12 in temporary directories, checks 96 combinations (two ASC modes,
six profiles, two engines, four containers), replacement rollback,
AUTO after unregister, and C API snapshot copies after GC.
[Snapshot C API](../../../doc/AVM2_CURSOR_IMAGE.md).

For visible native animation and the real host movie, see the [SDL tutorial](../../../doc/AVM2_CURSOR_SDL.md).
