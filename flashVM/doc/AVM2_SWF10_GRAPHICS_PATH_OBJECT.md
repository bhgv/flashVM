# flash.display.GraphicsPath (SWF 10)

[Русский](AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_graphics_path_object/README.md) · [Shared live vector C ABI](FVM_GRAPHICS_PATH_VECTOR_APPEND.md) · [Graphics.drawPath](AVM2_GRAPHICS_DRAWPATH.md)

## API and ownership

```actionscript
new GraphicsPath(commands:Vector.<int> = null,
                 data:Vector.<Number> = null,
                 winding:String = "evenOdd");
```

The native class uses the exact SWF 10 name and managed VM object identity. Both vectors are nullable, replaceable, and live: the constructor and property writes retain references rather than copying vector contents. If a method is called with a null vector, it creates the missing vector and publishes the reference only after successful append. The winding setter accepts only `evenOdd` and `nonZero`; otherwise it raises ArgumentError 2008 and leaves the previous winding unchanged.

| Method | Arguments | Command and values appended |
|---|---|---|
| moveTo | x, y | MOVE_TO, x, y |
| lineTo | x, y | LINE_TO, x, y |
| curveTo | controlX, controlY, anchorX, anchorY | CURVE_TO, four numbers |
| wideMoveTo | x, y | WIDE_MOVE_TO, 0, 0, x, y |
| wideLineTo | x, y | WIDE_LINE_TO, 0, 0, x, y |

Use the retained vectors with [Graphics.drawPath](AVM2_GRAPHICS_DRAWPATH.md) to create the visible shape. The GraphicsPath object alone does not draw.

## Shared execution architecture

[Native class table](../src/avm2/native_library_table.inc), [version gate](../src/avm2/builtin_version.hpp), [object implementation](../src/avm2/graphics_path_value.cpp) and [C ABI declaration](../include/flashvm/graphics_path.h#L70). Both interpreter and JIT share the method dispatcher. Coordinates are coerced before reading the current vectors; the common append helper validates the selector, reserves both buffers using shared work and memory bounds, and then appends without allocating. The numbers are copied, the vector identities preserved. Class properties are native managed edges traced by GC. Fixed vectors return RangeError 1126 before either vector changes.

The bounded finite-coordinate policy and lack of partial writes are FlashVM policies, not a claim of exact historical behavior for malformed input. SWF 9 may not resolve the class via ABC or reflection. The native object implements [IGraphicsPath and IGraphicsData](AVM2_SWF10_GRAPHICS_DATA.md). The object can also be passed in a [drawGraphicsData batch](FVM_GRAPHICS_CLIP_DRAW_DATA.md). `cubicCurveTo` is still not exposed.

The [multi-tick test](../tests/fixtures/avm2/graphics_path_object_gc/GraphicsPathObjectGCMovie.as) keeps the object in a document member while its vectors are held only through it. The host collects between ticks before the later append.

## Test

[SWF 10 fixture](../tests/fixtures/avm2/graphics_path_object/GraphicsPathObjectMovie.as) · [SWF 9 gate](../tests/fixtures/avm2/graphics_path_object_gate/GraphicsPathObjectGateMovie.as). Runtime signatures cross-checked against the [AIR SDK public reference](https://airsdk.dev/reference/actionscript/3.0/flash/display/GraphicsPath.html), not an Adobe Player conformance run.
