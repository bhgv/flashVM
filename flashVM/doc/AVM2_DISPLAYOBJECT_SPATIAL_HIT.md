# DisplayObject shape point queries in spatial trees

[Русский](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) · [C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_hit/README.md)

## Syntax

```actionscript
hitTestPoint(x:Number, y:Number, shapeFlag:Boolean = false):Boolean
```

Available in SWF 9; from 0.2518 the SWF 10+ `shapeFlag=true` route uses the shared native shape C API in interpreter and JIT. The method is also available as a bound Function. SWF 9 and AVM1 keep the previous path. Since 0.2519 the default `shapeFlag=false` and hitTestObject use [projected Stage bounds](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) for SWF10+.

| Argument | Meaning |
|---|---|
| x, y | Stage pixels. Nonfinite coordinates give false on the new route. |
| shapeFlag | true: painted geometry; false: previous object-bound check. |

Return Boolean. No live Matrix3D is created by a query. Existing call arity and numeric/Boolean coercion apply.

## Spatial geometry

A ray through the queried Stage pixel is mapped into each node's own plane, using the nearest inherited or authored camera. Test existing fill contours and positive-width ordinary strokes there. This is not a raster readback test. A flat node in a spatial ancestry can be tested spatially without promoting its local pose. A flat node with a spatial child is not sufficient reason to skip that child's plane. For example, an edge-on parent's own geometry can miss while a counter-rotated child hits.

At position (220,270), z=250, focal length 250 and camera center (100,150), a local 100×100 rectangle occupies Stage bounds (160,210)–(210,260). The point (180,230) hits the projected fill; (240,300) lies inside only the original affine rectangle. ScrollRect uses its content origin and half-open bounds with the same inverse mapping. Masks use their own planes.

[Adapter](../src/avm2/display_geometry.cpp#L247) · [Native C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md) · [AS3 regression](../tests/fixtures/avm2/swf10/SpatialShapeMovie.as).

## Limits

Screen-dependent stroke widths, hairlines and pixelHinting temporarily use affine testing. Spatial Scale9, text/bitmap-specific geometry, tight projected bounds, rendering, spatial drag and full Flash numeric compatibility remain open. No promise of pixel-accurate shape hits until projected raster integration is complete.

Since 0.2521 [AS3 geometric input](AVM2_SPATIAL_INPUT.md) uses [own shape admission](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) and a [shared pointer ray](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md). Spatial masks, viewport, hitArea, MouseEvent.localX/Y, getObjectsUnderPoint and mouseX/Y use spatial geometry. Older properties and flat chains retain their former route; 3D drag and rendering remain open.
