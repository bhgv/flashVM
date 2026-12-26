# DisplayObject.transform

[Русский](AVM2_DISPLAYOBJECT_TRANSFORM.ru.md) · [Guide](SCENE3D_CLIP.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_copy/README.md)

## Syntax and availability

```actionscript
import flash.geom.Transform;

var t:Transform = source.transform;
destination.transform = t;
```

The property was available in SWF 9; since 0.2515 assignment in SWF 10 uses the spatial transaction. SWF 9 retains its old 2D matrix/color copy. Stage rejects assignment of the whole transform under the legacy Stage setter policy; reading its Transform is allowed.

## Contract

| Operation | SWF 10 result |
|---|---|
| Read transform | Native wrapper bound to this DisplayObject. |
| Assign 2D source Transform | Copy local affine and color; detach destination spatial matrix. |
| Assign 3D source Transform | Copy coefficients and scalar-authoring state to an independent Matrix3D; copy local color. |
| Assign own Transform | No-op; retain attached Matrix3D identity. |

Destination children, parent, timeline, name and explicitly assigned camera are not replaced. Mutations of the old destination Matrix3D or source Matrix3D after the copy do not alter the new destination pose. One Matrix3D is not attached to two DisplayObjects. Under the current camera policy copy it separately through [perspectiveProjection](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md).

## Errors, ownership and execution

A null Transform is rejected (#2007). The type must be a Transform in this VM context. Allocation and geometry-read failures do not leave partial pose or color state; explicit source-getter side effects before the transaction remain. Both engines invoke the [C89 ABI](FVM_SCENE3D_CLIP_COPY_TRANSFORM.md). Synchronous, owner thread, no GPU wait. All AS3 objects are GC-managed.

[Adapter](../src/avm2/display_transform.cpp) · [Transaction](../src/capi/scene3d_clip_binding.cpp).

## Checked example

```actionscript
source.z = 80;
destination.transform = source.transform;
trace(destination.z, destination.transform.matrix3D !== source.transform.matrix3D);
source.z = 160;
trace(destination.z);
```

Expected `80 true`, then `80`. The complete runnable [tutorial](../examples/actionscript/swf10_spatial_copy/README.md) also demonstrates color, detachment and a 2D copy.

## Limits

Pixel rendering uses the legacy affine path. Exact camera-copy behavior, all Flash edge cases, projected bounds and hit testing need further evidence. Verification of Copy2D/Copy3D is not acceptance of the entire external geom_transform test.

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization, bounds and hit testing are not yet enabled.
