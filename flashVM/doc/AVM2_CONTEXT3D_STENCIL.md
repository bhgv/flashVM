# Context3D stencil controls (FP11.0 / SWF13)

[Русский](AVM2_CONTEXT3D_STENCIL.ru.md) · [Common C API](GRAPHICS_STENCIL.md) ·
[Real SWF tutorial](../examples/actionscript/swf13_stage3d_draw/README.md)

```actionscript
context.setStencilActions(triangleFace:String = "frontAndBack",
    compareMode:String = "always", actionOnBothPass:String = "keep",
    actionOnDepthFail:String = "keep",
    actionOnDepthPassStencilFail:String = "keep"):void
context.setStencilReferenceValue(referenceValue:uint,
    readMask:uint = 255, writeMask:uint = 255):void
```

A live configured context with D24S8 is required. The exact strings front,
back and frontAndBack select independent face rules; none and unknown strings
reject. Context3DCompareMode is shared with depth. Context3DStencilAction has
read-only KEEP, ZERO, SET, INVERT, INCREMENT_SATURATE, DECREMENT_SATURATE,
INCREMENT_WRAP, DECREMENT_WRAP strings. It cannot be instantiated. The optional
arguments default as shown; the reference/masks use the low eight bits of
typed uint arguments. Reference alone does not enable actions. Unknown
selectors and invalid arity reject before changing state.

Interpreter and JIT both call the same C API after rooted coercion. In the
reference rasterizer stencil failure takes precedence over depth failure;
shader discard suppresses all writes. The fourth event of the source-built
test exercises masked SET, depth failure increment, invalid draw rollback,
optional arguments, GC and actual RGBA8/D24S8 readback. Historical winding,
masked references and error IDs have not yet been independently compared
against Adobe.
