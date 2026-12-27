# Standard Mouse cursors (R10)

[Русский](AVM2_MOUSE_CURSOR.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_mouse_cursor/README.md) · [API profiles](AVM2_API_PROFILE.md)

A standard cursor is an opaque-context request, not a window handle or OS
global. The interpreter and JIT share the C API used by the embedding host.
Visibility and shape are independent.

| AS3 name | Value | C |
| --- | --- | --- |
| MouseCursor.AUTO | auto | [`FVM_CURSOR_AUTO`](../include/flashvm/mouse.h#L82) |
| MouseCursor.ARROW | arrow | [`FVM_CURSOR_ARROW`](../include/flashvm/mouse.h#L83) |
| MouseCursor.BUTTON | button | [`FVM_CURSOR_BUTTON`](../include/flashvm/mouse.h#L84) |
| MouseCursor.HAND | hand | [`FVM_CURSOR_HAND`](../include/flashvm/mouse.h#L85) |
| MouseCursor.IBEAM | ibeam | [`FVM_CURSOR_IBEAM`](../include/flashvm/mouse.h#L86) |

`Mouse.cursor` and MouseCursor are admitted from profile 10.0.
`Mouse.supportsCursor` from 10.1 reports the host declaration.
`Mouse.supportsNativeCursor` from 10.2 reads the independent host declaration
(initially false). From 10.2, a [registered custom name](AVM2_CURSOR_IMAGE.md)
is also accepted by Mouse.cursor. The calling plan selects the
profile, not the root movie. An unknown shape string raises ArgumentError
#2008 and leaves the previous request intact. Hide/Show change visibility only.

## C API

[flashvm/mouse.h](../include/flashvm/mouse.h), independent
[`FVM_CursorState`](../include/flashvm/mouse.h#L95) structure; ABI 4 unchanged. Example:

```c
FVM_CursorState state;
FVM_Result status;
state.struct_size = sizeof(state);
status = fvm_input_set_cursor_persistent(context, 1);
if (status == FVM_OK)
{
    status = fvm_input_get_cursor_state(context, &state);
}
```

Owner-thread calls only. Invalid struct size, shape or non-0/1 declaration
changes neither state nor output. Initial AUTO, visible, support=false.
The host declares persistent support only if it can present a persistent
pointer; pointer events do not depend on that declaration.
[`fvm_input_set_cursor_kind`](../include/flashvm/mouse.h#L125) does not call the OS. A presenter reads the
snapshot and applies the request using its own implementation.
Resolve AUTO at explicit stage coordinates with [fvm_input_resolve_cursor](FVM_INPUT_RESOLVE_CURSOR.md).

## Limits

The [SDL adapter](AVM2_CURSOR_SDL.md) applies standard and animated color shapes
and restores the host cursor. [MouseCursorData and registration](AVM2_CURSOR_DATA.md)
use the shared registry. [Automatic text/button selection](FVM_INPUT_RESOLVE_CURSOR.md) uses the current
scene; physical device and historical priority verification remain open. No physical pointer guarantee. No new file, network or browser access checks.

[Historical Mouse API version reference](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/ui/Mouse.html).

A known property gated by the calling profile raises `ReferenceError` 1069 on read and 1056 on write. An admitted read-only capability raises 1074 on write. The source-built test exercises these paths through both engines.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_CURSOR_ARROW` | enum constant | [include/flashvm/mouse.h:83](../include/flashvm/mouse.h#L83) |
| `FVM_CURSOR_AUTO` | enum constant | [include/flashvm/mouse.h:82](../include/flashvm/mouse.h#L82) |
| `FVM_CURSOR_BUTTON` | enum constant | [include/flashvm/mouse.h:84](../include/flashvm/mouse.h#L84) |
| `FVM_CURSOR_HAND` | enum constant | [include/flashvm/mouse.h:85](../include/flashvm/mouse.h#L85) |
| `FVM_CURSOR_IBEAM` | enum constant | [include/flashvm/mouse.h:86](../include/flashvm/mouse.h#L86) |
| `FVM_CursorState` | struct | [include/flashvm/mouse.h:95](../include/flashvm/mouse.h#L95) |
| `fvm_input_get_cursor_state` | function | [include/flashvm/mouse.h:106](../include/flashvm/mouse.h#L106) |
| `fvm_input_resolve_cursor` | function | [include/flashvm/mouse.h:119](../include/flashvm/mouse.h#L119) |
| `fvm_input_set_cursor_kind` | function | [include/flashvm/mouse.h:125](../include/flashvm/mouse.h#L125) |
| `fvm_input_set_cursor_persistent` | function | [include/flashvm/mouse.h:132](../include/flashvm/mouse.h#L132) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
