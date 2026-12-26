# DisplayObject coordinate queries in spatial trees

[Русский](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) · [C ABI](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md)

## Syntax and return values

| Method | Argument → result | Versions |
|---|---|---|
| localToGlobal(point:Point):Point | Local plane z=0 → stage pixels | SWF 9; spatial route in SWF 10 since 0.2516 |
| globalToLocal(point:Point):Point | Stage pixel → local plane intersection | Same |
| local3DToGlobal(point3d:Vector3D):Point | Local xyz → stage pixel; w ignored | SWF 10 |
| globalToLocal3D(point:Point):Vector3D | Stage pixel → local xyz, z=0 and w=0 | SWF 10 |

Each returns a new managed value. The method does not modify the input, promote a clip to 3D, or create a live Matrix3D. Null arguments use TypeError #2007; incompatible arguments to new spatial methods raise TypeError #1034 and wrong arity raises ArgumentError #1063. Legacy Point methods keep the previous coercion path. SWF 9 does not expose the new method names. Method reads, dynamic calls and bound methods pass through the same version gate.

## Geometry

The world matrix is composed from native poses and affine transforms, including scrollRect origins. A camera on the clip or nearest ancestor sets the field of view and vanishing point in stage pixels. For a world location (X,Y,Z), homogeneous W=1, the perspective equations are

```text
depth = 1 + Z / f
screen_x = (X + center_x * Z / f) / depth
screen_y = (Y + center_y * Z / f) / depth
```

The inverse queries intersect the corresponding ray with local z=0; they cannot recover arbitrary original depth from a pixel. An eye-plane/hidden point or degenerate inverse currently produces NaN x and y. With no pose anywhere and z=0, use the original double affine path, including SWF 9; a nonzero Vector3D z can request projection even for a flat tree.

[Native adapter](../src/avm2/display_geometry.cpp#L102) · [C snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) · [Math](../src/avm2/scene3d_math.cpp).

## Example

A child at (220,270) of a parent with z=250, focal length 250 and camera center (100,150) projects local (40,-20) to (180,200). The inverse returns the local (40,-20). See [actual regression](../tests/fixtures/avm2/swf10/SpatialPointMovie.as) and [tutorial](../examples/actionscript/swf10_spatial_points/README.md).

## Scope

This implementation follows the documented [DisplayObject query interface](https://airsdk.dev/reference/actionscript/3.0/flash/display/DisplayObject.html) and [projection center convention](https://airsdk.dev/reference/actionscript/3.0/flash/geom/PerspectiveProjection.html). Independent Flash output for arbitrary 3D queries, detached cameras and undefined intersections remains needed. This is query geometry only; perspective rendering, polygon clipping and projected object bounds remain separate work.

Since 0.2518 [spatial shape hits](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) use the [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md) and prepared plane. Fill paths, ordinary strokes, mask admission and scrollRect queries are supported. Exact projected object bounds, screen-dependent strokes, perspective rasterization and actual input remain open.

Since 0.2521 [AS3 geometric input](AVM2_SPATIAL_INPUT.md) uses [own shape admission](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) and a [shared pointer ray](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md). Spatial masks, viewport, hitArea, MouseEvent.localX/Y, getObjectsUnderPoint and mouseX/Y use spatial geometry. Older properties and flat chains retain their former route; 3D drag and rendering remain open.
