# Matrix3D.prependScale

[Русский](AVM2_MATRIX3D_PREPENDSCALE.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

prependScale(xScale:Number, yScale:Number, zScale:Number):void
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d.cpp#L306) · [Implementation](../src/avm2/matrix3d_math.cpp#L132)

## Parameters

xScale, yScale, zScale: dimensionless Number factors, each nonzero; negative reflection factors are accepted.

## Purpose, result and side effects

Scale the receiver in local coordinates. Multiply the first three columns, preserving translation. Return void.

## Errors and limits

A zero factor raises ArgumentError #2183 before mutation. Number conversion errors propagate; the code does not reject all nonfinite factors. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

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
m.appendTranslation(10, 20, 30);
m.prependScale(2, 3, 4);
trace(m.position.x, m.position.y, m.position.z);
```

Expected trace:

```text
10 20 30
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Matrix3DMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
