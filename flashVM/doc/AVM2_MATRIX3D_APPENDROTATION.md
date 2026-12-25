# Matrix3D.appendRotation

[Русский](AVM2_MATRIX3D_APPENDROTATION.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

appendRotation(degrees:Number, axis:Vector3D, pivotPoint:Vector3D=null):void
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d.cpp#L306) · [Implementation](../src/avm2/matrix3d_math.cpp#L146)

## Parameters

degrees: signed angle in degrees; axis: typed vector with a nonzero xyz direction; pivotPoint: optional typed pivot in pixels, default null means origin. Input w is ignored.

## Purpose, result and side effects

Normalize axis, build a rotation through pivotPoint and compose it in world/parent coordinates. Return void; supplied vectors are unchanged.

## Errors and limits

A null required matrix or vector raises TypeError #2007; a wrong object type raises #1034. Use a finite nonzero axis; degenerate/nonfinite directions are not a fully validated Player profile. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

Since 0.2511 a mutation of a [live Matrix3D](AVM2_TRANSFORM_MATRIX3D.md)
synchronizes its owner's affine XY through the [common C ABI transaction](FVM_SCENE3D_MATRIX3D_SET.md).
Nonfinite results are rejected (#2004); failure does not publish coefficients
or affine. This does not undo side effects of argument conversion callbacks.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var m:Matrix3D = new Matrix3D();
m.appendTranslation(2, 0, 0);
m.appendRotation(90, Vector3D.Z_AXIS);
trace(Math.round(m.position.x), Math.round(m.position.y));
```

Expected trace:

```text
0 2
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Matrix3DMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
