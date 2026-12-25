# Matrix3D.transpose

[Русский](AVM2_MATRIX3D_TRANSPOSE.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

transpose():void
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d.cpp#L365) · [Implementation](../src/avm2/matrix3d_math.cpp#L194)

## Parameters

No arguments.

## Purpose, result and side effects

Swap row and column of every off-diagonal entry in place; return void. Translation-column values move into the homogeneous row.

## Errors and limits

No geometry-specific exception is raised for ordinary numeric values. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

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
m.appendTranslation(1, 2, 3);
m.transpose();
trace(m.rawData[3], m.rawData[7], m.rawData[11], m.rawData[12]);
```

Expected trace:

```text
1 2 3 0
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Matrix3DMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
