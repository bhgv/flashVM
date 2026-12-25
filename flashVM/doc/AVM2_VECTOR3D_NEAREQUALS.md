# Vector3D.nearEquals

[Русский](AVM2_VECTOR3D_NEAREQUALS.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Vector3D;

nearEquals(toCompare:Vector3D, tolerance:Number, allFour:Boolean=false):Boolean
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/vector3d.cpp#L286) · [Implementation](../src/avm2/vector3d_math.cpp#L102)

## Parameters

toCompare: typed vector; tolerance: absolute component threshold in coordinate units; allFour: optional Boolean, default false.

## Purpose, result and side effects

Return true when every xyz absolute difference is strictly less than tolerance. With allFour=true this implementation reproduces the observed asymmetric Player comparison: abs(toCompare.w) must be less than tolerance, rather than abs(receiver.w-toCompare.w). Nonpositive tolerance cannot pass the xyz tests. Vectors are unchanged.

## Errors and limits

A null required vector raises TypeError #1009; a wrong object type raises #1034. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var a:Vector3D = new Vector3D(1, 2, 3, 4);
var b:Vector3D = new Vector3D(1, 2, 3, 0);
trace(a.nearEquals(b, 0.5, true), b.nearEquals(a, 0.5, true));
```

Expected trace:

```text
true false
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Vector3DMovie.as) · [Numeric and ABC regression](../tests/avm2_vector3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
