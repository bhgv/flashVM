# Vector3D.angleBetween

[Русский](AVM2_VECTOR3D_ANGLEBETWEEN.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Vector3D;

static angleBetween(a:Vector3D, b:Vector3D):Number
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/vector3d.cpp#L286) · [Implementation](../src/avm2/vector3d_math.cpp#L52)

## Parameters

a, b: two typed same-context vectors; xyz participates and w is ignored.

## Purpose, result and side effects

Return the angle between a.xyz and b.xyz in radians, in [0,pi] for finite nonzero operands. The cosine is clamped against numerical overshoot; a zero length gives NaN. Neither argument changes.

## Errors and limits

A null required vector raises TypeError #1009; a wrong object type raises #1034. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
trace(Math.round(Vector3D.angleBetween(Vector3D.X_AXIS, Vector3D.Y_AXIS) * 1000000));
```

Expected trace:

```text
1570796
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Vector3DMovie.as) · [Numeric and ABC regression](../tests/avm2_vector3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
