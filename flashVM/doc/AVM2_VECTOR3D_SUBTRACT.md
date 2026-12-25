# Vector3D.subtract

[Русский](AVM2_VECTOR3D_SUBTRACT.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Vector3D;

subtract(v:Vector3D):Vector3D
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/vector3d.cpp#L286) · [Implementation](../src/avm2/vector3d_math.cpp#L37)

## Parameters

v: Vector3D in the same context; its xyz values are used. w is ignored.

## Purpose, result and side effects

Return a fresh Vector3D whose xyz is the component-wise difference of receiver xyz - v.xyz. w is zero. Neither input changes.

## Errors and limits

A null required vector raises TypeError #1009; a wrong object type raises #1034. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var a:Vector3D = new Vector3D(1, 2, 3, 4);
var b:Vector3D = a.subtract(new Vector3D(2, 1, -1, 7));
trace(b.x, b.y, b.z, b.w);
```

Expected trace:

```text
-1 1 4 0
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Vector3DMovie.as) · [Numeric and ABC regression](../tests/avm2_vector3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
