# new Vector3D

[Русский](AVM2_VECTOR3D_CONSTRUCTOR.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Vector3D;

Vector3D(x:Number=0, y:Number=0, z:Number=0, w:Number=0)
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/vector3d.cpp#L244)

## Parameters

x, y, z: pixel coordinates or vector components; w: homogeneous component. Each is a Number, optional, default zero.

## Purpose, result and side effects

Create a managed Vector3D containing the four converted Number values. The object can be a point, displacement or orientation representation; the constructor does not normalize or project it.

## Errors and limits

More than four arguments raises #1063. Number conversion failures propagate before publication. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var v:Vector3D = new Vector3D(1, 2, 3, 4);
trace(v.x, v.y, v.z, v.w);
```

Expected trace:

```text
1 2 3 4
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Vector3DMovie.as) · [Numeric and ABC regression](../tests/avm2_vector3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
