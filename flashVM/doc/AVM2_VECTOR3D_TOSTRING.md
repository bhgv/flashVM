# Vector3D.toString

[Русский](AVM2_VECTOR3D_TOSTRING.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Vector3D;

toString():String
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/vector3d.cpp#L286) · [Implementation](../src/avm2/vector3d.cpp#L111)

## Parameters

No arguments.

## Purpose, result and side effects

Return a String in the form Vector3D(x, y, z), using the VM's Number spelling. w is intentionally absent. The receiver is unchanged.

## Errors and limits

No geometry-specific exception is raised for ordinary numeric values. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
trace(new Vector3D(1, 2, 3, 4).toString());
```

Expected trace:

```text
Vector3D(1, 2, 3)
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Vector3DMovie.as) · [Numeric and ABC regression](../tests/avm2_vector3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
