# fvm_pbj_filter_extended_grid

[Русский](FVM_PBJ_FILTER_EXTENDED_GRID.ru.md) · [Concepts](PBJ_FILTER_BOUNDS.md) · [C tutorial](../examples/embedding/pbj_filter/README.md)

Header: [flashvm/pbj_filter.h](../include/flashvm/pbj_filter.h). Library: flashvm; C90/C++98 since 0.2617.

Plan the complete output domain for a whole-source ShaderFilter with signed extensions,
without allocating pixels or accessing the VM. The original source origin maps to
destination (x,y). Extensions increase or contract the domain relative to that origin.
The returned grid describes pixel-center coordinates for a PBJ numerical plan; its
clip member selects the visible destination intersection without moving the sampling origin.

## Syntax

```c
FVM_Result fvm_pbj_filter_extended_grid(uint32_t source_width, uint32_t source_height,
    const FVM_PbjFilterExtensions *extensions, uint32_t dest_width, uint32_t dest_height,
    int32_t x, int32_t y, FVM_PbjFilterGrid *out);
```

| Argument | Meaning |
|---|---|
| source_width, source_height | Nonzero original bitmap dimensions, pixels. |
| extensions | Required borrowed descriptor; left, top, right, bottom signed pixel counts. Default zero at the caller; negative values crop. |
| dest_width, dest_height | Nonzero destination bitmap dimensions, pixels. |
| x, y | Signed pixel translation of the original source origin, not of the extended rectangle. |
| out | Required writable result; no ownership transferred. Must not overlap inputs. |

## Result and error behavior

On [FVM_OK](../include/flashvm/flashvm.h#L44), origin_x = 0.5 − leftExtension, origin_y = 0.5 − topExtension.
Grid width = source_width + leftExtension + rightExtension;
height = source_height + topExtension + bottomExtension.
The clip region's source_x/source_y are **indices in the extended grid** and its
dest_x/dest_y are indices in the actual destination. The grid start in destination
space is (x − leftExtension, y − topExtension). Use one-pixel steps and preserve the
full origin even when the visible destination intersection is smaller.

An extent that is zero or negative gives both dimensions zero, with all clip fields zero;
an entirely offscreen positive extent retains the full grid dimensions and has zero clip.
Positive extents above UINT32_MAX return [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) (representation bound);
zero source/destination dimensions or null pointers return [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).
All failures preserve out. Integer-derived intermediate arithmetic uses exact double
values, including shifts beyond int32 range. The function checks representation,
not actual buffer memory or execution budgets; the caller must check and reserve them.

No allocation, reads of bitmap data, callbacks, blocking or GC. Thread-safe with
independent output storage. The existing [bounds](PBJ_FILTER_BOUNDS.md) operation
retains signed negative sizes for generateFilterRect, whereas this raster planner
normalizes nonpositive areas to an empty grid.

## Example

A 10 × 8 source extended by left/top/right/bottom 5/6/7/8 gives a 22 × 22 grid
starting at center (−4.5,−5.5). For destination 8 × 6 and origin (2,1),
the visible window starts at grid (3,5) and destination (0,0), size 8 × 6.
Use the [sampled plan](PBJ_GRID.md) for all admitted grid samples and the window
to publish only destination bytes in the intersection.

[Implementation](../src/capi/pbj_filter.c) · [Regression](../tests/pbj_filter.c) ·
[BitmapData adapter](AVM2_SWF10_SHADER_FILTER.md). This is the explicit finite
FlashVM CPU geometry profile, not a claim of bit-exact historical Player behavior.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../include/flashvm/pbj_filter.h#L95) |
| `FVM_PbjFilterExtensions` | struct | [include/flashvm/pbj_filter.h:14](../include/flashvm/pbj_filter.h#L14) |
| `FVM_PbjFilterGrid` | struct | [include/flashvm/pbj_filter.h:73](../include/flashvm/pbj_filter.h#L73) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
