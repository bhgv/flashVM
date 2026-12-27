# C90 tutorial: affine and mapped PBJ grid in slices

[Русский](README.ru.md) · [API](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.md) · [Source](main.c)

Use a coordinate grid to evaluate a Shader in its own local space even when a shape
is rotated or sheared. This standalone example needs neither a VM nor an image.
The source declares a float2 input and a float2 output, then copies the two lanes
with MOV. The PBJ decoder opens those records; the numeric plan owns its own
validated operations, so the decoder directory can be released immediately.

From the repository root (CMake 3.10):

```sh
mkdir -p build/pbj-affine
cd build/pbj-affine
cmake ../../flashVM -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_pbj_affine_grid_main
./flashvm_examples_embedding_pbj_affine_grid_main
```

The grid is 2 × 2, origin (0.5, 0.5), diagonal increments (1, 1),
cross increments (2 per row for x, -3 per column for y).
The two consecutive calls evaluate samples 0–1 and 2–3 in the same full
eight-float buffer. Check the untouched tail after the first slice; use the
absolute next index to resume. Verify all values before reusing the plan.

```text
(0.5, 0.5)
(1.5, -2.5)
(2.5, 1.5)
(3.5, -1.5)
```

For a real shader, keep uniforms and textures stable between calls, stage the
output privately and publish only when every range succeeds. A poll callback
can cancel before the next sample. See the [grid guide](../../../doc/PBJ_GRID.md)
and [drawing tutorial](../../actionscript/swf10_graphics_shader_fill/README.md).


## Mapped range and visibility

The same immutable plan and input are reused with
[fvm_pbj_number_grid_run_mapped_range](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.md).
The callback reads a borrowed depth increment and evaluates a rational
coordinate transform at the absolute column/row. It returns [FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49) for
column 0, row 1. This commits zero output and a zero visibility byte without
running PBJ. The first call covers three samples, including the hidden one;
the remaining mask and output must still contain their sentinels. The next
call resumes at index 3. Print only after checking all coordinates and mask
bytes; destroy the plan after its final call.

```text
mapped 1 (0.50, 0.50)
mapped 1 (0.75, 0.25)
mapped 0 (0.00, 0.00)
mapped 1 (0.75, 0.75)
```

All buffers and callback state belong to the caller. A real projection can use
the existing [projective paint map](../../../doc/FVM_PROJECTIVE_PAINT.md);
its coordinates and mask must remain consistent across ranges. This small
rational map is educational, not a complete camera model.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
| `fvm_pbj_number_grid_run_mapped_range` | function | [include/flashvm/pbj_number_plan.h:120](../../../include/flashvm/pbj_number_plan.h#L120) |
<!-- source-links:end -->
