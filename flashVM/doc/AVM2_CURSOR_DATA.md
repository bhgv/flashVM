# MouseCursorData and AS3 registration (R10)

[Русский](AVM2_CURSOR_DATA.ru.md) · [Tutorial](../examples/actionscript/swf11_mouse_cursor_data/README.md) · [Shared C API](AVM2_CURSOR_IMAGE.md)

FP10.2 admits flash.ui.MouseCursorData and Mouse.registerCursor/
unregisterCursor. Static names and invocation follow the declaring
plan's profile. The fields are an exact Vector.<BitmapData>,
Number frameRate and Point hotSpot. This implementation initializes
them to null, 0 and Point(0,0). Older profiles do not acquire the new API.

Registration roots the vector and Point, then copies materialized
straight RGBA8 pixels through [`fvm_input_register_cursor`](../include/flashvm/cursor_image.h#L59). This is the
same C API used by interpreter, JIT, SDL and other hosts, not a second
AS3 registry. Mutating a BitmapData or Vector after registration does
not change the snapshot. Vector and Point are managed GC references
before the snapshot is taken.

Registration checks nonempty name, frame count/dimensions, live
BitmapData, equal image dimensions, integer in-bounds hotspot and a
finite nonnegative rate. It applies the [portable registry bounds](AVM2_CURSOR_IMAGE.md).
Invalid snapshots raise ArgumentError 2008, incompatible field or
descriptor types raise TypeError 1034, unknown unregister names raise
ArgumentError 2008. This describes the current implementation:
exact historical errors, defaults beyond the documented (0,0) hotspot
and deferred/unmaterialized BitmapData parity still need reference
player verification. User-object coercion to a cursor name and final-class
subclass rejection are not claimed as historical parity.

Native pointer presentation is the presenter's responsibility;
supportsNativeCursor is the separate host declaration.
The [SDL presenter](AVM2_CURSOR_SDL.md) consumes and animates the copied frames.
The registry works without a window. Registration does not claim
physical pointer support and introduces no file/network permissions.

[Historical reference](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/ui/MouseCursorData.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_register_cursor` | function | [include/flashvm/cursor_image.h:59](../include/flashvm/cursor_image.h#L59) |
<!-- source-links:end -->
