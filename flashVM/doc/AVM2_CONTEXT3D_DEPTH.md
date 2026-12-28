# Context3D depth and attachment clear (FP11.0 / SWF13)

[Русский](AVM2_CONTEXT3D_DEPTH.ru.md) · [C ABI](GRAPHICS_DEPTH.md) ·
[Source-built movie](../examples/actionscript/swf13_stage3d_draw/README.md)

```actionscript
context.configureBackBuffer(width:int, height:int, antiAlias:int,
                            enableDepthAndStencil:Boolean = true):void
context.setDepthTest(depthMask:Boolean, passCompareMode:String):void
context.clear(red:Number=0, green:Number=0, blue:Number=0, alpha:Number=1,
              depth:Number=1, stencil:uint=0, mask:uint=0xffffffff):void
```

With [antiAlias=0, 2, 4 or 8](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md),
enableDepthAndStencil=true (also the default) allocates the actual common
D24S8 back attachment, independently per sample. False disables it. Configuration is
bounded by the device byte budget; existing surfaces survive failure.
The other settings are described in [Stage3D](AVM2_STAGE3D.md).

setDepthTest enables comparison and selects independent depth write.
Context3DCompareMode exposes NEVER, LESS, EQUAL, LESS_EQUAL, GREATER,
NOT_EQUAL, GREATER_EQUAL, ALWAYS. Unknown strings reject.
Context3DClearMask exposes COLOR=1, DEPTH=2, STENCIL=4, ALL=7.
The low three clear mask bits select attachments; absent optional planes
are ignored in this guest adapter. Selected depth must be finite in [0,1];
stencil uses the low eight bits. Default depth=1, stencil=0, all mask bits.
Clear is independent of pipeline mask and draw state. Configure and clear
charge the execution work budget by bytes before mutation.

All methods use the common C API in interpreter and JIT. [Stencil tests and actions](AVM2_CONTEXT3D_STENCIL.md) use the same attachment; 2x/4x/8x CPU backbuffer and texture multisampling and bounded texture sampling are supported.
GPU and independent Adobe raster comparison remain open.
