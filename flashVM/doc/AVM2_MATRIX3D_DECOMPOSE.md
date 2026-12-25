# Matrix3D.decompose

[Русский](AVM2_MATRIX3D_DECOMPOSE.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

decompose(orientationStyle:String="eulerAngles"):Vector.<Vector3D>
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d_component_values.cpp#L105) · [Implementation](../src/avm2/matrix3d_components.cpp#L216)

## Parameters

orientationStyle: optional case-sensitive String, Orientation3D.EULER_ANGLES (eulerAngles) by default; alternatives AXIS_ANGLE (axisAngle) and QUATERNION (quaternion). Angles in decomposed components are radians.

## Purpose, result and side effects

Return a new Vector.<Vector3D> with three independent elements, translation, rotation and scale, in that order. Euler rotation uses xyz radians; axis-angle uses unit xyz plus angle w; quaternion uses xyz and scalar w. Remove perspective/shear; an odd reflection is carried by scale.z. Source unchanged.

## Errors and limits

Null style gives #2007, unsupported spelling #2187. Collapsed-axis completion is implemented; full historical singular-component parity remains open. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var m:Matrix3D = new Matrix3D();
m.appendScale(2, 3, 4);
m.appendTranslation(10, 20, 30);
var parts:Vector.<Vector3D> = m.decompose();
trace(parts.length, parts[0].x, parts[2].z);
```

Expected trace:

```text
3 10 4
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/ComponentsMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d_components.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
