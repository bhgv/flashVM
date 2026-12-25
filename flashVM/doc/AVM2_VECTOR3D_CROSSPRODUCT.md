# Vector3D.crossProduct

[Русский](AVM2_VECTOR3D_CROSSPRODUCT.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Vector3D;

crossProduct(v:Vector3D):Vector3D
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/vector3d.cpp#L286) · [Implementation](../src/avm2/vector3d_math.cpp#L21)

## Parameters

v: Vector3D in the same context; its xyz values are used. w is ignored.

## Purpose, result and side effects

Return a fresh vector perpendicular to both xyz operands, following receiver cross v. For X_AXIS cross Y_AXIS the result is (0,0,1,1); this implementation sets w=1. It is not automatically normalized.

## Errors and limits

A null required vector raises TypeError #1009; a wrong object type raises #1034. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var v:Vector3D = Vector3D.X_AXIS.crossProduct(Vector3D.Y_AXIS);
trace(v.x, v.y, v.z, v.w);
```

Expected trace:

```text
0 0 1 1
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Vector3DMovie.as) · [Numeric and ABC regression](../tests/avm2_vector3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
