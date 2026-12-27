# Context-owned custom cursor snapshots (R10)

[Русский](AVM2_CURSOR_IMAGE.ru.md) · [Standard shapes](AVM2_MOUSE_CURSOR.md) · [C tutorial](../examples/embedding/cursor_image/README.md)

A context stores copied RGBA8 cursor frames independently of SDL, the
interpreter, JIT and GC. From FP10.2 (SWF 11), AS3 may select a name
registered by the host. The getter returns a managed string, not borrowed
registry memory.

## C API

[flashvm/cursor_image.h](../include/flashvm/cursor_image.h)

| API | Contract |
| --- | --- |
| [`fvm_input_register_cursor`](../include/flashvm/cursor_image.h#L59) | Copy frames and atomically insert/replace a counted name. |
| [`fvm_input_unregister_cursor`](../include/flashvm/cursor_image.h#L65) | Remove a name; if selected, request AUTO. |
| [`fvm_input_select_cursor`](../include/flashvm/cursor_image.h#L72) | Select a name, without changing visibility or capability. |
| [`fvm_input_get_cursor_name`](../include/flashvm/cursor_image.h#L79) | Query the counted name; copy with a trailing NUL. |
| [`fvm_input_get_cursor_image`](../include/flashvm/cursor_image.h#L88) | Read active dimensions, hotspot, rate, count and revision; NOT_FOUND for standard shapes. |
| [`fvm_input_copy_cursor_frame`](../include/flashvm/cursor_image.h#L89) | Copy a frame by current revision; stale revision returns NOT_FOUND. |
| [`fvm_input_set_cursor_native`](../include/flashvm/cursor_image.h#L95), [`fvm_input_get_cursor_native`](../include/flashvm/cursor_image.h#L96) | Independent declaration of native custom presentation, initially false. |

Owner thread only. Frames are contiguous straight RGBA8, top-left,
row-major without padding, all the same dimensions. Zero rate requests
the first frame; positive rate is metadata, not a VM timer. Hotspot is
an in-bounds integer image coordinate. Counted UTF-8/WTF-8 names compare
as UTF-16 including NUL and lone surrogates; standard names are reserved.
No cross-context sharing, OS handle or VM storage pointer is implied.
Replacement preserves selection, increments the owner-local revision
and leaves visibility intact. Failed validation or allocation preserves
the previous snapshot. Only the current revision can be copied.

Portable implementation bounds (not historical player limits):
32×32 per frame, 64 frames, 64 names, 255 name bytes and 8 MiB retained
pixels per context (or a smaller nonzero configured memory limit).
Replacement may temporarily allocate new pixels before releasing old.

## AS3 and hosts

`Vector.<BitmapData>` has exact nullable element type and qualified
identity, not an Object vector alias. This prepares MouseCursorData.
AMF serialization of this specific vector is not added.

On FP10.2+ `Mouse.supportsNativeCursor` reads the explicit host
declaration, independently of supportsCursor; it does not block
registry operations. SDL currently presents standard forms only and
declares false for custom native images. A custom request releases its
standard shape lease. Custom frame animation, MouseCursorData,
registerCursor/unregisterCursor in AS3, physical presentation and
target-specific AUTO are separate remaining work.

## Reproduce

From an out-of-tree CMake build with examples and tests:

```sh
cmake --build . --target flashvm_examples_embedding_cursor_image_main
./flashvm_examples_embedding_cursor_image_main
cmake --build . --target flashvm_tests_avm2_cursor
ctest -R '^flashvm_tests_avm2_cursor$' -V
```

The C90 example probes copies, Unicode names, failed replacement,
revision, bounds, GC and independent contexts. Original AS3 checks
exact typed vector writes and custom selection in both engines, with
older profiles rejecting selection. No SWF is tracked.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_copy_cursor_frame` | function | [include/flashvm/cursor_image.h:89](../include/flashvm/cursor_image.h#L89) |
| `fvm_input_get_cursor_image` | function | [include/flashvm/cursor_image.h:88](../include/flashvm/cursor_image.h#L88) |
| `fvm_input_get_cursor_name` | function | [include/flashvm/cursor_image.h:79](../include/flashvm/cursor_image.h#L79) |
| `fvm_input_get_cursor_native` | function | [include/flashvm/cursor_image.h:96](../include/flashvm/cursor_image.h#L96) |
| `fvm_input_register_cursor` | function | [include/flashvm/cursor_image.h:59](../include/flashvm/cursor_image.h#L59) |
| `fvm_input_select_cursor` | function | [include/flashvm/cursor_image.h:72](../include/flashvm/cursor_image.h#L72) |
| `fvm_input_set_cursor_native` | function | [include/flashvm/cursor_image.h:95](../include/flashvm/cursor_image.h#L95) |
| `fvm_input_unregister_cursor` | function | [include/flashvm/cursor_image.h:65](../include/flashvm/cursor_image.h#L65) |
<!-- source-links:end -->
