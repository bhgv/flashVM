# PerspectiveProjection.toMatrix3D

[Русский](AVM2_PERSPECTIVEPROJECTION_TOMATRIX3D.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.PerspectiveProjection;

toMatrix3D():Matrix3D
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/perspective.cpp#L341) · [Implementation](../src/avm2/perspective.cpp#L57)

## Parameters

No arguments.

## Purpose, result and side effects

Return a new projection matrix with focal length f in coefficients 0 and 5, coefficient 11 = 1 and coefficient 15 = 0. Transforming then dividing by W uses z as depth. The projectionCenter offset is not included here. Camera and previous returned matrices are unchanged.

## Errors and limits

Since 0.2514 the camera can be attached to a clip or Stage; the matrix remains independent and performs no viewport clipping. Parameter writes reject nonfinite or unrepresentable focus. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var camera:PerspectiveProjection = new PerspectiveProjection();
camera.focalLength = 100;
var m:Matrix3D = camera.toMatrix3D();
trace(m.rawData[0], m.rawData[5], m.rawData[11], m.rawData[15]);
```

Expected trace:

```text
100 100 1 0
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/ProjectionMovie.as) · [Numeric and ABC regression](../tests/avm2_projection.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)

Since 0.2514 see also [attached perspective cameras](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md): local settings and nearest-camera lookup, not perspective rasterization.
