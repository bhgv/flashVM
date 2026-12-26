# fvm_graphics_path_vector_append, fvm_graphics_path_validate_command

[Русский](FVM_GRAPHICS_PATH_VECTOR_APPEND.ru.md) · [Numeric path decoder](FVM_GRAPHICS_PATH_BUILD.md) · [C++98 internal tutorial](../examples/embedding/graphics_path_vector/README.md)

## Purpose

Validate and append a single GraphicsPath selector and its coordinates to two *live* AVM2 typed vectors without creating a graphics device or calling script. Interpreter and JIT can use the same C ABI. This is native infrastructure for GraphicsPath; the ActionScript object methods are not exposed by this change.

```c
#include <flashvm/graphics_path.h>

FVM_Result fvm_graphics_path_validate_command(
    long command, const double *coordinates,
    size_t coordinate_count, unsigned int swf_version);

FVM_Result fvm_graphics_path_vector_append(
    FVM_Context *context, FVM_Object *commands, FVM_Object *data,
    long command, const double *coordinates,
    size_t coordinate_count, unsigned int swf_version);
```

[Validate declaration](../include/flashvm/graphics_path.h#L59) · [Implementation](../src/capi/graphics_path.cpp#L153) · [Append declaration](../include/flashvm/graphics_path.h#L70) · [Implementation](../src/capi/graphics_path_vector.cpp#L68)

## Parameters

| Parameter | Meaning |
|---|---|
| context | Live owning VM context, not collecting, releasing or destroying. |
| commands | Rooted, same-context exact Vector.&lt;int&gt;; must not be fixed. |
| data | Rooted, same-context exact Vector.&lt;Number&gt;; may be fixed only for NO_OP. |
| command | Selector from [graphics_path.h](../include/flashvm/graphics_path.h). |
| coordinates, coordinate_count | Borrowed contiguous doubles, exact count per selector (0, 2, 4 or 6). Null is accepted only with zero count. |
| swf_version | Declaring SWF version; 10+; cubic needs 13+. This does not enable SWF 13 playback. |

The validator uses the same selector and coordinate rules as [fvm_graphics_path_build](FVM_GRAPHICS_PATH_BUILD.md). Wide selectors preserve the ignored pair but do not validate its values. There is no implicit coordinate conversion or partial path publication.

## Results and lifetime

- [FVM_OK](../include/flashvm/flashvm.h#L44) — command plus operands appended; both original vector identities and previous elements preserved. The input array may then be changed or released. The separate validator never allocates or mutates objects.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — bad selector, count, used coordinate, ownership, type, fixed vector or context state.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — version not admitted by the path selector.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — native allocation failure, configured per-vector size limit, or path command/coordinate cap.
- [FVM_ERROR](../include/flashvm/flashvm.h#L45) — shared execution work exhausted.

Both buffers are reserved before changing either logical length. Allocation failure, fixed length or exhausted work leave elements and lengths unchanged; internal capacity and consumed work are not rolled back. Vectors are rooted by the caller and must remain live during the call. Use only on the owning VM thread. The function does not validate previous vector contents or winding; validate the full stream when drawing.

[Regression](../tests/avm2_graphics_path_vector.cpp) tests exact types, ownership, fixed lengths, limits, work exhaustion, copying, version gates and decoding after GC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_path_build` | function | [include/flashvm/graphics_path.h:37](../include/flashvm/graphics_path.h#L37) |
| `fvm_graphics_path_validate_command` | function | [include/flashvm/graphics_path.h:59](../include/flashvm/graphics_path.h#L59) |
| `fvm_graphics_path_vector_append` | function | [include/flashvm/graphics_path.h:70](../include/flashvm/graphics_path.h#L70) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
