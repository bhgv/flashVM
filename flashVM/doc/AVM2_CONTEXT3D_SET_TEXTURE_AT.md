# Context3D.setTextureAt

[Русский](AVM2_CONTEXT3D_SET_TEXTURE_AT.ru.md) · [TextureBase](AVM2_STAGE3D_TEXTURES.md) · [AGAL tex](GRAPHICS_TEX_PROGRAM.md)

```actionscript
import flash.display3D.textures.TextureBase;
// Context3D method:
setTextureAt(sampler:int, texture:TextureBase):void
```

For SWF13 / FP11 profile and later supported profiles. `sampler` is 0..7,
selecting fs0..fs7; `texture` is a live Texture or CubeTexture created by
this Context3D, or null for unbind. No return value. The wrapper first
validates/coerces arguments, then calls [native bind](FVM_GRAPHICS_TEXTURE_BIND.md)
and changes the strong GC slot only on success. A selected texture survives
collection, and explicit dispose removes every slot selecting it. Neither
replacement nor unbind disposes storage. Context disposal releases all slots.

RangeError: slot out of range. TypeError: wrong texture type. ArgumentError:
foreign or disposed texture. Error: unavailable context. On rejection the
previous slot remains. Synchronous owner-thread call, no pixel upload or GPU
submission. The current tex accepts 2D or cube at the base level; the bound resource must match the instruction.

```actionscript
ctx.setTextureAt(7, texture);
ctx.drawTriangles(indices, 0, 1);
ctx.setTextureAt(7, null);
```

The [source-built movie](../examples/actionscript/swf13_stage3d_draw/README.md)
sets up the program, UV and textures, collects between events, checks actual
pixels and exercises disposal in both execution engines.
