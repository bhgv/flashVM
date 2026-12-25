# Utils3D.projectVector

[Русский](AVM2_UTILS3D_PROJECTVECTOR.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Utils3D;

static projectVector(m:Matrix3D, v:Vector3D):Vector3D
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/utils3d.cpp#L109) · [Implementation](../src/avm2/utils3d.cpp#L93)

## Parameters

m: same-context projection matrix; v: typed xyz point in pixels, input w ignored.

## Purpose, result and side effects

Apply the matrix as to a point, compute reciprocal of transformed W rounded to binary32, multiply xyz and round results to binary32. Return a new managed Vector3D whose w retains the transformed depth. Inputs unchanged.

## Errors and limits

A null required matrix or vector raises TypeError #2007; a wrong object type raises #1034. Zero depth uses IEEE arithmetic, possibly infinity or NaN; no clipping or visibility test is performed. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var camera:PerspectiveProjection = new PerspectiveProjection();
camera.focalLength = 100;
var v:Vector3D = Utils3D.projectVector(camera.toMatrix3D(), new Vector3D(2, 4, 2));
trace(v.x, v.y, v.z, v.w);
```

Expected trace:

```text
100 200 1 2
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Utils3DMovie.as) · [Numeric and ABC regression](../tests/avm2_utils3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
