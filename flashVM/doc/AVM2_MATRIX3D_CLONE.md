# Matrix3D.clone

[Русский](AVM2_MATRIX3D_CLONE.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

clone():Matrix3D
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d.cpp#L365) · [Implementation](../src/avm2/matrix3d.cpp#L365)

## Parameters

No arguments.

## Purpose, result and side effects

Return an independent managed copy of all sixteen raw coefficients. Changes to either matrix do not affect the other.

## Errors and limits

No geometry-specific exception is raised for ordinary numeric values. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var a:Matrix3D = new Matrix3D();
a.appendTranslation(1, 2, 3);
var b:Matrix3D = a.clone();
b.appendTranslation(2, 0, 0);
trace(a.position.x, b.position.x);
```

Expected trace:

```text
1 3
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Matrix3DMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
