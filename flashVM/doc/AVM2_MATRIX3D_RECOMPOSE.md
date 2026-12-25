# Matrix3D.recompose

[Русский](AVM2_MATRIX3D_RECOMPOSE.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

recompose(components:Vector.<Vector3D>, orientationStyle:String="eulerAngles"):Boolean
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d_component_values.cpp#L105) · [Implementation](../src/avm2/matrix3d_components.cpp#L237)

## Parameters

components: same-context typed vector, first three entries are translation, rotation and scale. Additional entries ignored. orientationStyle: optional case-sensitive String, Orientation3D.EULER_ANGLES (eulerAngles) by default; alternatives AXIS_ANGLE (axisAngle) and QUATERNION (quaternion). Angles in decomposed components are radians.

## Purpose, result and side effects

Construct an affine matrix from the three components and return true. If fewer than three components or an entry is null, return false without replacing receiver. Rotation representation must match style. Zero scale is permitted and can make a singular result.

## Errors and limits

A null required matrix or vector raises TypeError #2007; a wrong object type raises #1034. Unknown style #2187; invalid quaternion #2004. The component vector is not retained. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

Since 0.2511 a mutation of a [live Matrix3D](AVM2_TRANSFORM_MATRIX3D.md)
synchronizes its owner's affine XY through the [common C ABI transaction](FVM_SCENE3D_MATRIX3D_SET.md).
Nonfinite results are rejected (#2004); failure does not publish coefficients
or affine. This does not undo side effects of argument conversion callbacks.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var parts:Vector.<Vector3D> = Vector.<Vector3D>([new Vector3D(1, 2, 3), new Vector3D(), new Vector3D(2, 3, 4)]);
var m:Matrix3D = new Matrix3D();
trace(m.recompose(parts), m.position.x, m.determinant);
```

Expected trace:

```text
true 1 24
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/ComponentsMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d_components.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)

[Live Matrix3D attachment: ownership and detachment contract](AVM2_TRANSFORM_MATRIX3D.md).
