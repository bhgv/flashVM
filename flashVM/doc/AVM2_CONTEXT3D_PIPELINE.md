# Context3D color pipeline edits (FP11.0 / SWF13)

[Русский](AVM2_CONTEXT3D_PIPELINE.ru.md) · [Native pipeline](GRAPHICS_DEVICE.md) ·
[Indexed AS3 tutorial](../examples/actionscript/swf13_stage3d_draw/README.md)

```actionscript
context.setBlendFactors(sourceFactor:String, destinationFactor:String):void
context.setCulling(triangleFaceToCull:String):void
context.setColorMask(red:Boolean, green:Boolean, blue:Boolean, alpha:Boolean):void
context.setScissorRectangle(rectangle:Rectangle):void
```

All four methods require a live configured Context3D and exact argument
count. The wrapper converts typed arguments, then calls the common C API:

- [set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md) selects two of the ten exact read-only Context3DBlendFactor constants. The shared CPU reference uses component-wise additive blending, not straight-alpha composition. Invalid strings reject atomically.
- [set_culling](FVM_GRAPHICS_DEVICE_SET_CULLING.md) selects the exact
  Context3DTriangleFace.NONE, FRONT, BACK, or FRONT_AND_BACK strings
  ("none", "front", "back", "frontAndBack"). Unknown strings reject.
  The class constants are read-only and the class cannot be instantiated.
- [set_color_mask](FVM_GRAPHICS_DEVICE_SET_COLOR_MASK.md) controls independent
  RGBA lanes during drawing. A false lane preserves the previous destination;
  clear and present are independent existing operations.
- [set_scissor_rect](FVM_GRAPHICS_DEVICE_SET_SCISSOR_RECT.md) snapshots the
  rectangle without retaining it. Null disables scissor. Finite coordinates
  round outwards and clip to the configured surface; an empty/disjoint rect
  suppresses all sampling. Nonfinite coordinates reject.

Other pipeline fields survive each edit; successful surface reconfiguration
resets to defaults. Provider rejection preserves the whole previous state.
The exact screen winding and fractional scissor convention are reference
FlashVM behavior, not yet independently verified Adobe pixels. [Stencil tests/actions](AVM2_CONTEXT3D_STENCIL.md) are available on the common reference. [Reference texture sampling](GRAPHICS_AGAL_TEXTURE.md) uses the same path. See the [depth API](AVM2_CONTEXT3D_DEPTH.md). All methods use the
same native entry for interpreter and JIT.
