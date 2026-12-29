# Context3D.drawTriangles

[Русский](AVM2_CONTEXT3D_DRAW_TRIANGLES.ru.md) · [Native raster API](GRAPHICS_DRAW.md) ·
[AS3 tutorial](../examples/actionscript/swf13_stage3d_draw/README.md)

```actionscript
context.drawTriangles(indexBuffer:IndexBuffer3D, firstIndex:int = 0,
                      numTriangles:int = -1):void
```

FP11.0 / SWF13 admission. The buffer must belong to this exact live Context3D.
firstIndex counts indices, not triangles; -1 draws all complete remaining
triples, zero validates the surface and buffer/range without shader execution.
Disposal, foreign buffer, invalid range, missing binding or unsupported
native state produces the appropriate Stage3D exception. A selected Program3D,
required vertex bindings and constant banks are used by the same C function
in interpreter and JIT: [fvm_graphics_device_draw_triangles_counted](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_COUNTED.md).
The native work callback charges the existing VM budget and respects worker
cancellation. Drawing is synchronous, atomic on error, updates the active target; back requires explicit present. Texture scope
requires a successful nonzero clear before nonempty draws. This checkpoint supports optional [reference D24S8 and depth testing](AVM2_CONTEXT3D_DEPTH.md);
[Stencil](AVM2_CONTEXT3D_STENCIL.md) and [tex](AVM2_CONTEXT3D_SET_TEXTURE_AT.md) are supported in the reference path; [Texture targets](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) use the same path; GPU, automatic LOD, Stage composition and Adobe pixel equivalence remain open.

[AS3 color pipeline edits](AVM2_CONTEXT3D_PIPELINE.md).

[SWF26 / FP15](SWF26_SUBSET.md#preserve) allows drawing and capture without the first clear when both selection and use qualify. See the compatible D24S8 transfer rules.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles_counted` | function | [include/flashvm/graphics_draw.h:90](../include/flashvm/graphics_draw.h#L90) |
<!-- source-links:end -->
