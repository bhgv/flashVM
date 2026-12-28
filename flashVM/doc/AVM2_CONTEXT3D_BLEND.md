# Context3D.setBlendFactors (FP11.0 / SWF13)

[Русский](AVM2_CONTEXT3D_BLEND.ru.md) · [Reference equation and C API](GRAPHICS_BLEND.md) ·
[SWF tutorial](../examples/actionscript/swf13_stage3d_draw/README.md)

```actionscript
context.setBlendFactors(sourceFactor:String, destinationFactor:String):void
```

A configured live reference Context3D is required. Both exact strings are
coerced before mutation, then the common C API stores them. The ten read-only
Context3DBlendFactor constants are ZERO="zero", ONE="one",
SOURCE_COLOR="sourceColor", ONE_MINUS_SOURCE_COLOR="oneMinusSourceColor",
SOURCE_ALPHA="sourceAlpha", ONE_MINUS_SOURCE_ALPHA="oneMinusSourceAlpha",
DESTINATION_COLOR="destinationColor", ONE_MINUS_DESTINATION_COLOR="oneMinusDestinationColor",
DESTINATION_ALPHA="destinationAlpha", ONE_MINUS_DESTINATION_ALPHA="oneMinusDestinationAlpha".
The class cannot be instantiated; invalid strings or wrong arity reject
without changing the previous accepted state. Configuration resets to
replacement; subsequent color mask/depth/scissor/culling edits preserve the
explicit factors. Interpreter and JIT share the C entry.

The fifth presentation event of the real SWF regression draws half-alpha red
over blue, then tests invalid batch rollback, invalid selector and a green-only
color mask. Expected RGBA at (0,0): 128,128,128,191. Other samples remain blue.
The reference allows every selector in both operand positions; historical
Adobe profile-specific restrictions and exact error IDs still need comparison.
