# Matrix3D.deltaTransformVector

[Русский](AVM2_MATRIX3D_DELTATRANSFORMVECTOR.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

deltaTransformVector(v:Vector3D):Vector3D
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d.cpp#L334) · [Implementation](../src/avm2/matrix3d_math.cpp#L168)

## Parameters

v: same-context typed vector with xyz in local coordinates; its w field is ignored.

## Purpose, result and side effects

Treat v as a displacement and omit the fourth column; compute xyz and the homogeneous W from the first three columns. Return a new managed vector; no perspective division and neither input changes.

## Errors and limits

A null required matrix or vector raises TypeError #2007; a wrong object type raises #1034. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var m:Matrix3D = new Matrix3D();
m.appendScale(2, 3, 4);
m.appendTranslation(10, 20, 30);
var v:Vector3D = m.deltaTransformVector(new Vector3D(1, 2, 3));
trace(v.x, v.y, v.z, v.w);
```

Expected trace:

```text
2 6 12 0
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Matrix3DMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
