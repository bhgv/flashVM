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
pixels, or null. Since 0.2511 the getter returns the same live Matrix3D, not a
copy. The setter attaches it to one clip and atomically synchronizes XY.
Mutators, position and rawData writes update that clip. Since 0.2512,
[translation x/y/z](AVM2_DISPLAYOBJECT_Z.md) is synchronized in both directions
without replacing the live object. Writing z=0 also promotes an affine clip. Reading rawData or
position, clone() and getRelativeMatrix3D() produce independent values.
While a pose exists, the AS3 matrix getter returns null. Setting an ordinary
matrix detaches the pose; matrix3D=null resets the local affine to identity.
Setting [matrix](AVM2_TRANSFORM_MATRIX.md) to null promotes the existing local
affine, leaving an already spatial pose unchanged.

## Errors, ownership and limits

Wrong type raises TypeError #1034; nonfinite coefficients raise ArgumentError
#2004. Attaching the same Matrix3D to another DisplayObject raises ArgumentError
#2189 (see the [TransformBasics oracle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics)).
Use clone() for a second clip or detach the first. Invalid input or allocation
failure keeps the previous ownership, affine and coefficients. Both managed
edges are collected, including unreachable cycles. Owner thread only; do not
transfer live references across contexts. A mutation requests a redraw without
waiting on a device.

Projected rendering, bounds and input remain open. The entire external
[geom_transform trace](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/geom_transform/output.txt)
is not accepted yet.

Since 0.2513 the same matrix also synchronizes [scales and angles](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md). A clone copies the coefficients, not scalar authoring metadata.

## Example

```actionscript
var pose:Matrix3D = new Matrix3D();
pose.appendTranslation(50, 20, 100);
group.transform.matrix3D = pose;
pose.appendTranslation(30, 0, 0);
trace(group.transform.matrix3D === pose, group.transform.matrix3D.position);
```

```text
true Vector3D(80, 20, 100)
```

[C ABI](FVM_SCENE3D_CLIP_BIND_MATRIX3D.md) · [Adapter](../src/avm2/transform_spatial.cpp#L71)

Since 0.2514 see also [attached perspective cameras](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md): local settings and nearest-camera lookup, not perspective rasterization.

Since 0.2515 [whole Transform assignment](AVM2_DISPLAYOBJECT_TRANSFORM.md) creates an independent destination Matrix3D and leaves its local camera unchanged.
