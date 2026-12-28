# Indexed reference color drawing (R16)

[Русский](GRAPHICS_DRAW.ru.md) · [Device](GRAPHICS_DEVICE.md) ·
[Vertex attributes](GRAPHICS_VERTEX.md) · [AGAL programs](GRAPHICS_PROGRAM.md) ·
[C90 tutorial](../examples/embedding/graphics_draw/README.md)

The CPU device can execute an indexed triangle submission without a GPU,
window, driver or new shader parser. It reads the existing typed geometry,
uses the selected admitted AGAL pair and device constants, clips in homogeneous
coordinates, and evaluates the fragment program for covered pixel centers.
Clip space is x/y in [-w,w], z in [0,w]. The reference convention is clockwise
front faces in top-left screen coordinates; it is not an Adobe pixel oracle.
Perspective-correct varying interpolation uses the actual vertex outputs.
The current viewport, scissor, culling, replace/source-over blend, [factor pairs](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md) and color mask
are honored. Discard preserves the destination.

The optional reference surface ABI uses a synchronous read and a final
transactional replace of the configured back RGBA8 surface. Scratch is one back RGBA8 copy and, if enabled, one [D24S8](GRAPHICS_DEPTH.md) copy
(in addition to the retained device budget); work is
bounded by [FVM_GRAPHICS_DRAW_MAX_TRIANGLES](../include/flashvm/graphics_draw.h#L15) and [FVM_GRAPHICS_DRAW_MAX_SAMPLES](../include/flashvm/graphics_draw.h#L16).
Failed submissions preserve the complete back, front and depth/stencil images, including
earlier triangles in the same submission. Only explicit present publishes
the back image to the front.

[AS3 drawTriangles](AVM2_CONTEXT3D_DRAW_TRIANGLES.md).

## API

- [fvm_graphics_device_create_with_reference_draw](FVM_GRAPHICS_DEVICE_CREATE_WITH_REFERENCE_DRAW.md)
- [fvm_graphics_device_draw_triangles](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.md)
- [fvm_graphics_device_draw_triangles_counted](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_COUNTED.md)
- [fvm_graphics_vertex_bind](FVM_GRAPHICS_VERTEX_BIND.md)
- [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.md)
- [fvm_graphics_device_set_pipeline](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md)

Depth and [stencil](GRAPHICS_STENCIL.md) tests/updates require the optional D24S8 attachment. The reference path does not implement cube sampling, implicit LOD, render targets, GPU submission, Stage composition. A degenerate W=0 clip polygon apex is rejected.
Existing device providers need not add this optional ABI; there is no implicit
fallback for their draw calls. See the [native pixel regression](../tests/graphics_draw.c)
for exact coverage, perspective, clipping and rollback checks.

[AS3 color pipeline edits](AVM2_CONTEXT3D_PIPELINE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_with_reference_draw` | function | [include/flashvm/graphics_draw.h:42](../include/flashvm/graphics_draw.h#L42) |
| `fvm_graphics_device_draw_triangles` | function | [include/flashvm/graphics_draw.h:70](../include/flashvm/graphics_draw.h#L70) |
| `fvm_graphics_device_draw_triangles_counted` | function | [include/flashvm/graphics_draw.h:81](../include/flashvm/graphics_draw.h#L81) |
| `fvm_graphics_device_set_pipeline` | function | [include/flashvm/graphics_device.h:362](../include/flashvm/graphics_device.h#L362) |
| `FVM_GRAPHICS_DRAW_MAX_SAMPLES` | macro / define | [include/flashvm/graphics_draw.h:16](../include/flashvm/graphics_draw.h#L16) |
| `FVM_GRAPHICS_DRAW_MAX_TRIANGLES` | macro / define | [include/flashvm/graphics_draw.h:15](../include/flashvm/graphics_draw.h#L15) |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:100](../include/flashvm/graphics_program.h#L100) |
| `fvm_graphics_vertex_bind` | function | [include/flashvm/graphics_vertex.h:88](../include/flashvm/graphics_vertex.h#L88) |
<!-- source-links:end -->
