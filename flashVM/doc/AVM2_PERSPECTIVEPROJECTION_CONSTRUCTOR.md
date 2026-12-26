# new PerspectiveProjection

[Русский](AVM2_PERSPECTIVEPROJECTION_CONSTRUCTOR.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.PerspectiveProjection;

PerspectiveProjection()
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/perspective.cpp#L230) · [Implementation](../src/avm2/perspective.cpp#L41)

## Parameters

No arguments.

## Purpose, result and side effects

Create a standalone managed numeric camera with 55-degree field of view, width 500 pixels and projection center (250,250). Read or set its properties through the linked guide.

## Errors and limits

No geometry-specific exception is raised for ordinary numeric values. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var camera:PerspectiveProjection = new PerspectiveProjection();
trace(camera.fieldOfView, camera.projectionCenter.x, camera.projectionCenter.y);
```

Expected trace:

```text
55 250 250
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/ProjectionMovie.as) · [Numeric and ABC regression](../tests/avm2_projection.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)

Since 0.2514 see also [attached perspective cameras](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md): local settings and nearest-camera lookup, not perspective rasterization.
