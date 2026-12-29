# Context3D.setRenderToTexture

**0.2831 · SWF25 Standard** — [colorOutputIndex · MRT](#mrt).

**0.2829 · SWF25 Standard** — [RGBA_HALF_FLOAT](AVM2_CONTEXT3D_TEXTURE_FORMAT.md#half) in slots fs0–15 and as a 2D or cube target. The following reference describes baseline.

[Русский](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) · [Stage3D](AVM2_STAGE3D.md) · [Native target scope](GRAPHICS_RENDER_TARGET.md) · [Runnable AS3 tutorial](../examples/actionscript/swf13_stage3d_draw/README.md)

## Syntax

```actionscript
context.setRenderToTexture(texture:TextureBase,
    enableDepthAndStencil:Boolean = false,
    antiAlias:int = 0, surfaceSelector:int = 0):void
```

FP11.0 / SWF13 baseline. Synchronous owner-thread call on the current configured Context3D. A live RGBA8 Texture or CubeTexture from this exact context must be supplied; selection does not transfer ownership. Mip zero is selected. surfaceSelector is 0 for 2D, 0..5 for cube (+X, −X, +Y, −Y, +Z, −Z). antiAlias accepts 0 (one sample), 2, 4 or 8 on the built-in CPU. Multisampling allocates temporary RGBA8 samples (four bytes per sample); every successful draw resolves to the texture. A true depth/stencil flag creates independent temporary D24S8 (four bytes per sample) at depth 1 and stencil 0 within the retained device budget. The createTexture/createCubeTexture optimization flag is accepted as a hint without changing CPU storage. No blocking I/O is performed.

On success the scope holds a strong managed reference, sets the full target viewport, disables scissor and routes ordinary clear, draw, and pipeline edits to the target. A successful clear with a nonzero effective mask is required before a nonempty draw in this early profile; zero-triangle draws only validate the current target and geometry. Color remains in the selected texture. Front pixels, back dimensions and present serial are unchanged. Only the exact selected face is written; other mips/faces are preserved. Shader reads of the target object itself are rejected.

Invalid face, disposed/foreign texture or antiAlias outside 0/2/4/8 raises ArgumentError; a wrong object type raises TypeError. A missing live Context3D raises Error; allocation or execution budget failures propagate. Errors do not replace the previous target. Dispose of the selected texture, successful configureBackBuffer, present or context disposal ends the scope. Present still publishes only the backbuffer. Returning to back releases temporary color and depth/stencil samples and restores the preserved back pipeline. Geometry, programs, constants and texture sampling slots remain device-wide.

## Example

```actionscript
var result:Texture = context.createTexture(2, 2, Context3DTextureFormat.BGRA, true);
context.setRenderToTexture(result, true);
context.clear(0, 0, 0, 1);
context.drawTriangles(indices, 0, 1);
context.setRenderToBackBuffer();
context.setTextureAt(0, result);
```

The example assumes valid bound geometry and a program that does not read result during the write pass. Bind a sampling program only for the next pass. The complete [source-built movie](../examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) covers rejected selections, two-pass pixels and GC.

The [common C entry](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.md) owns native selection; [managed adapter](../src/avm2/stage3d_render_target.cpp) performs argument conversion, GC edges and budget checks for both interpreter and JIT. [Return to back](AVM2_CONTEXT3D_SET_RENDER_TO_BACK_BUFFER.md). [Multisample contract](GRAPHICS_MULTISAMPLE.md) · [MSAA example](../examples/actionscript/swf13_stage3d_multisample/README.md). Automatic mipmaps, exact historical global pipeline state and physical GPU behavior remain open; the scoped CPU path does not claim Adobe equivalence.

<a id="mrt"></a>
## SWF25 · Standard MRT

With effective FP14 in SWF25 the optional fifth argument is
`colorOutputIndex:int = 0`. Earlier APIs retain four arguments.
Indices 1–3 require [CPU Standard](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md).
Select slot 0 first. This starts a new scope and removes any previous
auxiliary bindings. For subsequent slots supply distinct textures with
the same dimensions, depth choice and sample count. Holes are valid,
for example 0 and 3. Mip zero, cube faces 0–5, RGBA8 and
[RGBA16F](AVM2_CONTEXT3D_TEXTURE_FORMAT.md#half) are supported.
One texture cannot occupy two slots even on different faces. All targets
must belong to the current device and have streaming disabled.

Call clear after selecting the outputs. A color clear applies to all of
them. D24S8 is shared. The shader must write exactly the active outputs
and cannot sample the targets. For 2/4/8 samples, separate retained color
arrays are charged to the device. Upload marks only the affected face
for re-expansion. Failed selection preserves the previous scope. Failed
draw preserves resolved colors, samples and depth. Disposing any selected
target, successful configureBackBuffer, present or setRenderToBackBuffer
releases the whole scope.

This example assumes a configured backbuffer, distinct textures a and b,
bound buffers and an AGAL2 program that writes oc0 and oc3.

```actionscript
context.setRenderToTexture(a, true, 4, 0, 0);
context.setRenderToTexture(b, true, 4, 0, 3);
context.clear(0, 0, 0, 1);
context.drawTriangles(indices, 0, 1);
context.setRenderToBackBuffer();
```

[Context3D](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#setRenderToTexture()) ·
[ABC](../tests/avm2_stage3d_standard_mrt.inc) · [CPU](../src/capi/graphics_target_mrt.inc) ·
[AGAL2](GRAPHICS_AGAL2.md#guest-mrt-02831).

[SWF26 / FP15](SWF26_SUBSET.md#preserve) allows drawing and capture without the first clear when both selection and use qualify. See the compatible D24S8 transfer rules.

[FP16 Standard Constrained](SWF27_SUBSET.md#limited) uses the same Standard host budget with an independent single-output profile. See the register and texture limits.
