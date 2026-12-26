# fvm_graphics_clip_draw_path and fvm_graphics_clip_append_path

[Русский](FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md) · [Numeric decoder](FVM_GRAPHICS_PATH_BUILD.md) · [AS3 binding](AVM2_GRAPHICS_DRAWPATH.md) · [C89 tutorial](../examples/embedding/graphics_path/README.md)

## Purpose

Publish a separate retained drawing path in a native MovieClip using its current fill and stroke styles. The interpreter, JIT and host share this implementation; no script callback or VM re-entry is required.

```c
#include <flashvm/graphics_path.h>

FVM_Result fvm_graphics_clip_append_path(
    FVM_Context *context, FVM_Object *clip,
    const FVM_Path *path, unsigned int winding);

FVM_Result fvm_graphics_clip_draw_path(
    FVM_Context *context, FVM_Object *clip,
    const long *commands, size_t command_count,
    const double *coordinates, size_t coordinate_count,
    unsigned int winding, unsigned int swf_version);
```

| Function | Declaration | Implementation |
|---|---|---|
| append_path | [header](../include/flashvm/graphics_path.h#L46) | [source](../src/capi/graphics_path_clip.cpp#L270) |
| draw_path | [header](../include/flashvm/graphics_path.h#L51) | [source](../src/capi/graphics_path_clip.cpp#L304) |

## Parameters

| Parameter | Contract |
|---|---|
| context, clip | Existing context and native drawing clip owned by it. Call on the VM owner thread; retain the clip as a GC root where required. |
| path | Borrowed valid native path, first command MOVE if nonempty. The function copies it. |
| commands, command_count, coordinates, coordinate_count, swf_version | As in [numeric decoder](FVM_GRAPHICS_PATH_BUILD.md); uses the clip's retained pen instead of a separate pen argument. |
| winding | [`FVM_GRAPHICS_PATH_NONZERO`](../include/flashvm/graphics_path.h#L24) (0) or [`FVM_GRAPHICS_PATH_EVEN_ODD`](../include/flashvm/graphics_path.h#L25) (1). |

On success the new retained path and final cursor are published together; empty input leaves drawing state unchanged. A source path can be destroyed or reused after append. The current paint selectors are copied according to the existing retained-style ownership model; this does not snapshot mutable bitmap pixels. A failed operation does not publish partially decoded commands or change the pen. An unpublished allocation may be reclaimed by GC later.

Results: [`FVM_OK`](../include/flashvm/flashvm.h#L44), [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) (malformed, wrong owner, invalid context or winding), [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) (decoder version gate), [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) (allocation or retained storage bound). Maximum 4,096 retained paths and 65,536 commands in one retained path. C90 ABI; C++98 core.

## Limitations

Each call publishes a separate retained part. [GraphicsPath](AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) and [drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.md) are implemented. Cross-call fill merging and historical argument-error cases still require compatibility work. Existing renderer limitations continue to apply to gradient, bitmap and spatial strokes.

[Shared triangle API](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `fvm_graphics_clip_append_path` | function | [include/flashvm/graphics_path.h:46](../include/flashvm/graphics_path.h#L46) |
| `fvm_graphics_clip_draw_path` | function | [include/flashvm/graphics_path.h:51](../include/flashvm/graphics_path.h#L51) |
| `FVM_GRAPHICS_PATH_EVEN_ODD` | macro / define | [include/flashvm/graphics_path.h:25](../include/flashvm/graphics_path.h#L25) |
| `FVM_GRAPHICS_PATH_NONZERO` | macro / define | [include/flashvm/graphics_path.h:24](../include/flashvm/graphics_path.h#L24) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
