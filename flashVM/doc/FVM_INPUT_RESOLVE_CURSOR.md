# fvm_input_resolve_cursor — presentation cursor

[Русский](FVM_INPUT_RESOLVE_CURSOR.ru.md) · [Mouse cursor overview](AVM2_MOUSE_CURSOR.md) · [SDL adapter](AVM2_CURSOR_SDL.md)

Resolve the logical cursor request at a point in the *current* AVM2 scene.
For example, an embedding host can recompute the presentation after a script
moves a button beneath a stationary pointer. This is separate from changing
the pointer or delivering events.

## Declaration

[`fvm_input_resolve_cursor`](../include/flashvm/mouse.h#L123) from
`flashvm/mouse.h`; link the FlashVM library.

```c
FVM_Result fvm_input_resolve_cursor(FVM_Context *context,
    double stage_x, double stage_y, FVM_CursorKind *out);
```

| Argument | Contract |
| --- | --- |
| context | Borrowed live context, on its owner thread, outside teardown and GC |
| stage_x, stage_y | Finite stage pixels, not device pixels or twips; may be fractional and outside the authored rectangle |
| out | Required caller-owned location for the resulting enum, untouched on failure |

## Result and ownership

[`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes a single enum. Explicit ARROW, HAND, BUTTON, IBEAM
or CUSTOM requests are returned unchanged; AUTO is resolved using the shared
frontmost input target (including masks, visibility, mouseEnabled and
mouseChildren). A selectable or input TextField requests IBEAM. A SimpleButton
or nearest Sprite with buttonMode requests HAND when its useHandCursor is true,
otherwise ARROW. A plain target or a miss in an active Stage returns ARROW.
Before an AVM2 Stage exists, AUTO is returned; the presenter may restore its
baseline. No AVM1 automatic selection is introduced.

[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects invalid context, coordinates or output pointer.
The existing bounded scene traversal can report [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) (work/cancellation),
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) (temporary allocation) or other scene errors. No output is
published on failure. The temporary traversal borrows the scene on the owning
thread and retains required objects; it transfers no pointers or resources to
the caller. No new stage is created, no mouse event is delivered, and neither
the published pointer position nor the logical request/visibility/capability
is changed. The function can allocate and is not a constant-time query.

## Use

```c
FVM_CursorKind shape;
FVM_Result result = fvm_input_resolve_cursor(context, stage_x, stage_y, &shape);
if (result == FVM_OK)
{
    /* Translate shape into the native window SDK's cursor selection. */
}
```

See the [source-only AS3 tutorial and test](../examples/actionscript/swf10_mouse_cursor/README.md)
and [implementation](../src/capi/input_cursor_resolve.cpp).
The SDL adapter uses the last coordinates published by the host; other
presenters can pass freshly transformed coordinates after resize. Historical
cursor precedence in mixed movies, AVM1 automatic buttons and physical
devices remain separate validation items. No OS cursor is created by this API.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_CursorKind` | enum | [include/flashvm/mouse.h:84](../include/flashvm/mouse.h#L84) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_input_resolve_cursor` | function | [include/flashvm/mouse.h:123](../include/flashvm/mouse.h#L123) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
