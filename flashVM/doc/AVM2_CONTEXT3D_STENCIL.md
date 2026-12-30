# Context3D stencil (FP11.0 / SWF13)

[Русский](AVM2_CONTEXT3D_STENCIL.ru.md) · [C ABI](GRAPHICS_STENCIL.md) · [AS3 tutorial](../examples/actionscript/swf13_stage3d_draw/README.md)

```actionscript
context.setStencilActions(triangleFace:String="frontAndBack",
    compareMode:String="always", actionOnBothPass:String="keep",
    actionOnDepthFail:String="keep", actionOnDepthPassStencilFail:String="keep"):void
context.setStencilReferenceValue(referenceValue:uint, readMask:uint=255,
    writeMask:uint=255):void
```

The eight read-only Context3DStencilAction constants are KEEP, ZERO, SET, INVERT,
INCREMENT_SATURATE, DECREMENT_SATURATE, INCREMENT_WRAP, DECREMENT_WRAP.
All five action arguments are optional; reference requires one argument and
both masks default to 255. Explicit arguments are coerced in source order
before borrowing the live device. Invalid strings and invalid arity reject
without publishing state. Low eight bits of uint arguments are used.
The configured device must have D24S8. Both calls share the native contract
in interpreter and JIT. Stencil state and writes are independent of color
write mask and culling state; both tests must pass before color or depth writes.
A failed depth test selects depth_fail without comparing stencil. No physical
GPU or Adobe compatibility claim. [AIR API](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#setStencilActions()).

[Mask example and GLES or CPU selection](STAGE3D_GLES.md)
