# Context3D.setTextureAt

**0.2829 · SWF25 Standard** — [RGBA_HALF_FLOAT](AVM2_CONTEXT3D_TEXTURE_FORMAT.md#half) in slots fs0–15 and as a 2D or cube target. The following reference describes baseline.

[Русский](AVM2_CONTEXT3D_SET_TEXTURE_AT.ru.md) · [Textures](AVM2_STAGE3D_TEXTURES.md) · [AGAL tex](GRAPHICS_AGAL_TEXTURE.md) · [Tutorial](../examples/actionscript/swf13_stage3d_draw/README.md)

```actionscript
ctx.setTextureAt(sampler:int, texture:TextureBase):void
```

Select a live Texture or CubeTexture of the same current Context3D in fs0–fs7, or null to unbind (undefined coerces to null). Slot is coerced to int before borrowing resources; wrong slot raises RangeError, wrong type TypeError, disposed/foreign texture ArgumentError, unavailable context Error. Failure leaves previous binding. Selection does not validate the current shader or sample immediately. At draw, all referenced sampler slots must have matching dimension, logical encoding and provider read support.

Context3D strongly roots each selected wrapper until replaced, unbound, explicitly disposed or context disposal. Native slots remain weak tokens. Texture disposal clears all its matching slots; collector finalization never traverses a managed owner. Explicit configureBackBuffer/program selection/reupload preserve slots. No asynchronous work, new texture allocation or framebuffer modification. Synchronous owner-thread; available in admitted SWF13 Stage3D profile. Both engines use [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.md). Actual SWF execution with ASC requires the existing external test compiler; only the native path has been locally run.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_sampler.h:109](../include/flashvm/graphics_sampler.h#L109) |
<!-- source-links:end -->
