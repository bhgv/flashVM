# Context3D.setRenderToBackBuffer

[Русский](AVM2_CONTEXT3D_SET_RENDER_TO_BACK_BUFFER.ru.md) · [Texture selection](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) · [Native scope](GRAPHICS_RENDER_TARGET.md)

```actionscript
context.setRenderToBackBuffer():void
```

FP11.0 / SWF13. No arguments. On the owner thread of a live configured Context3D, end the selected texture scope and return to the preserved backbuffer. Temporary D24S8 and multisample color storage are released and the strong managed target edge and first-clear flag are removed; the texture's color remains available for sampling. Back pipeline/stencil and dimensions are restored by the reference scope. Programs, buffers, constants and sampler bindings remain as selected. This operation does not present or clear anything; it is idempotent on a configured backbuffer. Lost/unconfigured device and invalid argument count reject. No blocking or guest reentry is needed. Failure preserves the previous scope.

```actionscript
context.setRenderToBackBuffer();
context.setTextureAt(0, result);
```

The second call assumes result is alive and belongs to the same context. Select a compatible shader then draw and present. See the [complete tutorial](../examples/actionscript/swf13_stage3d_draw/README.md), [native return API](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.md), and [shared AS3 adapter](../src/avm2/stage3d_render_target.cpp). The reference path restores back state, not a claim of exact historical global state semantics.
