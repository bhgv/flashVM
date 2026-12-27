# C90 tutorial: affine PBJ grid in two slices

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
absolute next index to resume. Finally destroy the plan and verify all values.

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
