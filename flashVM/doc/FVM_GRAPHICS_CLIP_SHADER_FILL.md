# fvm_graphics_clip_shader_fill

[Русский](FVM_GRAPHICS_CLIP_SHADER_FILL.ru.md) · [Concepts](AVM2_SWF10_GRAPHICS_SHADER_FILL.md) · [AS3 tutorial](../examples/actionscript/swf10_graphics_shader_fill/README.md)

Header: [flashvm/graphics_shader.h](../include/flashvm/graphics_shader.h).
Library: flashvm, C90/C++98 public ABI, since 0.2614.

Select a retained finite PBJ Shader paint for a native Graphics pen. Use the same
entry from an embedding application or from the interpreter/JIT's typed AS3
dispatcher. This changes the paint, not the geometry or the shader's own state.

```c
FVM_Result fvm_graphics_clip_shader_fill(FVM_Context *context, FVM_Object *clip,
    FVM_Object *shader, const FVM_Affine *matrix, int stroke, unsigned int swf_version);
```

| Parameter | Meaning |
|---|---|
| context | Required live owner context, called on its owner thread. |
| clip | Borrowed native drawable clip, same context, with native drawing state. |
| shader | Borrowed non-null native Shader of the same context. Output arity must be three (RGB) or four (RGBA) for active painting. |
| matrix | Optional borrowed [FVM_Affine](../include/flashvm/path.h#L39) in local pixels; null selects identity. Each of six coefficients must be finite and within ±1,000,000; absolute determinant at least 1e-20. Copied before publication. |
| stroke | 0 selects shape fill; 1 selects active line paint. Inactive line remains inactive after type/matrix validation, without opening the plan. No other values. |
| swf_version | Calling movie container version, at least 10. |

The operation validates the plan, uniform inputs and required texture bindings
before replacing the pen. It captures the current program, uniform values,
binding identities and matrix. It retains managed image identities, not a second
copy of all pixel data; renderer-side snapshots read their current contents.
No script callbacks. Use [path](FVM_GRAPHICS_CLIP_DRAW_PATH.md) or
[batch](FVM_GRAPHICS_CLIP_DRAW_DATA.md) operations to emit actual geometry.
Existing native drawing/GC storage owns the published descriptor.

| Result | Meaning |
|---|---|
| [FVM_OK](../include/flashvm/flashvm.h#L44) | Style selected or inactive stroke unchanged. |
| [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) | Wrong context/type, invalid matrix, unsupported output arity, absent or invalid input, or invalid drawing state. |
| [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) | SWF below 10, or PBJ plan/input outside the admitted profile. |
| [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) | Allocation failure or native reservation limit. |
| [FVM_ERROR](../include/flashvm/flashvm.h#L45) | Shared execution budget/cancellation or numerical failure. |

On failure the pen is unchanged. Subsequent rasterization can independently
fail (e.g. a captured texture disposed since selection, numerical failure,
work or destination bound). No guest code or background thread is started.
The destination is not written until the tile has completed. Rendering respects
the CPU limitations listed in the [conceptual guide](AVM2_SWF10_GRAPHICS_SHADER_FILL.md).
Keep borrowed references valid throughout the call; never call across owners.
See [style implementation](../src/standard/shader_paint.cpp),
[raster path](../src/standard/shader_paint_render.cpp),
[typed entry](../src/avm2/graphics_shader.cpp) and
[affine grid API](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md).

For inverse projections or masked sample domains use the [mapped-range C API](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md); hidden samples advance without PBJ execution or texture reads.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:377](../src/core/runtime.hpp#L377) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_clip_shader_fill` | function | [include/flashvm/graphics_shader.h:29](../include/flashvm/graphics_shader.h#L29) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
