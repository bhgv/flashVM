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
| append_path | [header](../include/flashvm/graphics_path.h#L46) | [source](../src/capi/graphics_path_clip.cpp#L91) |
| draw_path | [header](../include/flashvm/graphics_path.h#L51) | [source](../src/capi/graphics_path_clip.cpp#L189) |

## Parameters

| Parameter | Contract |
|---|---|
| context, clip | Existing context and native drawing clip owned by it. Call on the VM owner thread; retain the clip as a GC root where required. |
| path | Borrowed valid native path, first command MOVE if nonempty. The function copies it. |
| commands, command_count, coordinates, coordinate_count, swf_version | As in [numeric decoder](FVM_GRAPHICS_PATH_BUILD.md); uses the clip's retained pen instead of a separate pen argument. |
| winding | `FVM_GRAPHICS_PATH_NONZERO` (0) or `FVM_GRAPHICS_PATH_EVEN_ODD` (1). |

On success the new retained path and final cursor are published together; empty input leaves drawing state unchanged. A source path can be destroyed or reused after append. The current paint selectors are copied according to the existing retained-style ownership model; this does not snapshot mutable bitmap pixels. A failed operation does not publish partially decoded commands or change the pen. An unpublished allocation may be reclaimed by GC later.

Results: `FVM_OK`, `FVM_INVALID_ARGUMENT` (malformed, wrong owner, invalid context or winding), `FVM_UNSUPPORTED` (decoder version gate), `FVM_OUT_OF_MEMORY` (allocation or retained storage bound). Maximum 4,096 retained paths and 65,536 commands in one retained path. C90 ABI; C++98 core.

## Limitations

Each call publishes a separate retained part. Cross-call fill merging, GraphicsPath objects, drawGraphicsData, drawTriangles, UVT, and all historical argument-error cases remain separate compatibility work. Existing renderer limitations continue to apply to gradient, bitmap and spatial strokes.
