# DisplayObject: projected bounds

[Русский](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_bounds/README.md)

## Methods

| Method | SWF 10+ behavior |
|---|---|
| getBounds(stage) | Stage envelope including local stroke width. |
| getRect(stage) | Same, excluding stroke width. |
| hitTestPoint(x, y, false) | Test point in the Stage envelope. |
| hitTestObject(other) | Overlap of two independently computed Stage AABBs. |
| hitTestPoint(x, y, true) | Separate shape test. |

All complex Stage bounds operations use the same C ABI for interpreter, JIT and host. Flat chains retain the previous double path; SWF9 and AVM1 do not switch to spatial bounds. getBounds(this), getRect(this) and arbitrary target coordinate spaces still use the former path.

Empty/hidden geometry produces a zero rectangle and does not hit. An eye-plane crossing currently fails the query; the policy near the eye still needs Player comparison. Curves, stroke scaling and visible raster bounds are not certified as exact.

[C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) · [Shape query](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) · [AS3 test](../tests/fixtures/avm2/swf10/SpatialBoundsMovie.as)
