# Transform.matrix3D

[Русский](AVM2_TRANSFORM_MATRIX3D.ru.md) · [Guide](SCENE3D_CLIP.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)

## Syntax and availability

```actionscript
import flash.geom.Transform;
import flash.geom.Matrix3D;

public function get matrix3D():Matrix3D
public function set matrix3D(value:Matrix3D):void
```

SWF 10 profile, FlashVM 0.2509. Missing in SWF 9; late reads/writes raise
ReferenceError #1069/#1056.

## Arguments, result and side effects

value is a finite column-major binary32 spatial matrix, XYZ translation in
pixels, or null. The getter returns a separately managed Matrix3D, or null
if the clip has no authored pose. The setter copies all 16 coefficients and
atomically synchronizes the six XY affine coefficients. While a pose exists,
the AS3 matrix getter returns null. Setting an ordinary matrix clears the pose;
matrix3D=null retains the current affine XY fallback. Editing the input or
returned matrix does not edit the clip without another assignment.

## Errors, ownership and limits

Wrong type raises TypeError #1034; nonfinite coefficients raise ArgumentError
#2004. Invalid input or allocation failure preserves both prior transforms.
Allocation of the result can fail. The VM owns and collects managed values;
live references must not cross contexts. Owner-thread setter requests a frame
update and does not wait on a device. Subsequent scalar changes,
perspectiveProjection, exact Player null semantics, whole-Transform copying,
projection, bounds and input remain open.

## Example

```actionscript
var pose:Matrix3D = new Matrix3D();
pose.appendTranslation(50, 20, 100);
group.transform.matrix3D = pose;
trace(group.transform.matrix3D.position);
```

```text
Vector3D(50, 20, 100)
```

[C ABI](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) · [Adapter](../src/avm2/transform_spatial.cpp#L65)
