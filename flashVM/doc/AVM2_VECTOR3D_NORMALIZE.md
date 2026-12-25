# Vector3D.normalize

[Русский](AVM2_VECTOR3D_NORMALIZE.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Vector3D;

normalize():Number
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/vector3d.cpp#L286) · [Implementation](../src/avm2/vector3d_math.cpp#L74)

## Parameters

No arguments.

## Purpose, result and side effects

Return the original Euclidean xyz length. For nonzero length, divide xyz by it in place; the w field is unchanged. For a zero vector, return zero and leave it unchanged.

## Errors and limits

IEEE nonfinite input may propagate nonfinite results; no zero-length exception is raised. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var v:Vector3D = new Vector3D(3, 4, 0, 2);
var oldLength:Number = v.normalize();
trace(oldLength, Math.round(v.x * 10), Math.round(v.y * 10), v.w);
```

Expected trace:

```text
5 6 8 2
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Vector3DMovie.as) · [Numeric and ABC regression](../tests/avm2_vector3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
