# Vector3D.project

[Русский](AVM2_VECTOR3D_PROJECT.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Vector3D;

project():void
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/vector3d.cpp#L286) · [Implementation](../src/avm2/vector3d_math.cpp#L86)

## Parameters

No arguments.

## Purpose, result and side effects

Divide receiver xyz by its current w in place, retaining w. Return void. This is homogeneous division only, not a camera or clip hit test.

## Errors and limits

Zero w follows ordinary IEEE division and can produce infinity or NaN; there is no clipping. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var v:Vector3D = new Vector3D(2, 4, 6, 2);
v.project();
trace(v.x, v.y, v.z, v.w);
```

Expected trace:

```text
1 2 3 2
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Vector3DMovie.as) · [Numeric and ABC regression](../tests/avm2_vector3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
