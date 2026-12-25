# Utils3D.projectVectors

[Русский](AVM2_UTILS3D_PROJECTVECTORS.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Utils3D;

static projectVectors(m:Matrix3D, verts:Vector.<Number>, projectedVerts:Vector.<Number>, uvts:Vector.<Number>):void
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/utils3d.cpp#L109) · [Implementation](../src/avm2/utils3d.cpp#L51)

## Parameters

m: projection matrix; verts: packed xyz triples; projectedVerts: xy Number pairs; uvts: UVT Number triples. All vectors must be the same-context Number specialization; use separate buffers.

## Purpose, result and side effects

For each full triple project one point, write xy outputs and update only T to 1/W in the texture vector. Retain U,V and existing unused entries. Grow a short nonfixed uvts to input length and projectedVerts to 2*floor(input.length/3). Trailing incomplete input is ignored by projection. Return void.

## Errors and limits

A null required matrix or vector raises TypeError #2007; a wrong object type raises #1034. Short fixed vectors raise #1126. UVT growth occurs before projectedVerts growth; an error in the second growth can leave the first length changed. Zero depth follows IEEE. Arbitrary output aliasing is not guaranteed. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var camera:PerspectiveProjection = new PerspectiveProjection();
camera.focalLength = 100;
var xyz:Vector.<Number> = Vector.<Number>([2, 4, 2, 6, 8, 4]);
var xy:Vector.<Number> = new Vector.<Number>();
var uvt:Vector.<Number> = Vector.<Number>([0, 0, 0, 1, 1, 0]);
Utils3D.projectVectors(camera.toMatrix3D(), xyz, xy, uvt);
trace(xy.join(','), uvt.join(','));
```

Expected trace:

```text
100,200,150,200 0,0,0.5,1,1,0.25
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Utils3DMovie.as) · [Numeric and ABC regression](../tests/avm2_utils3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
