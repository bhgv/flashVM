# new Matrix3D

[Русский](AVM2_MATRIX3D_CONSTRUCTOR.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

Matrix3D(v:Vector.<Number>=null)
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d.cpp#L190) · [Implementation](../src/avm2/matrix3d.cpp#L190)

## Parameters

v: optional same-context Vector.<Number>, with exactly 16 entries in four successive columns; null is the default.

## Purpose, result and side effects

Create identity if v is null, omitted or has a different length. For length 16, copy entries into binary32 coefficients. The supplied vector is not retained.

## Errors and limits

Wrong vector specialization or object type raises #1034. Numeric values are rounded; this constructor does not reject all nonfinite coefficients. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var m:Matrix3D = new Matrix3D();
trace(m.rawData[0], m.rawData[5], m.rawData[10], m.rawData[15]);
```

Expected trace:

```text
1 1 1 1
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Matrix3DMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
