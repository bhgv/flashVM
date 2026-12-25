# Matrix3D.transformVectors

[Русский](AVM2_MATRIX3D_TRANSFORMVECTORS.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

transformVectors(vin:Vector.<Number>, vout:Vector.<Number>):void
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d.cpp#L365) · [Implementation](../src/avm2/matrix3d_math.cpp#L168)

## Parameters

vin: typed packed Number vector, complete xyz triples; vout: typed Number destination, may be the same object. Required length is 3*floor(vin.length/3).

## Purpose, result and side effects

Transform complete triples as points with translation, writing xyz without homogeneous division. Ignore a trailing incomplete input triple and leave existing extra output elements untouched. A short nonfixed output grows; the receiver is unchanged.

## Errors and limits

A null required matrix or vector raises TypeError #2007; a wrong object type raises #1034. A short fixed vector raises #1126. Work and memory budgets apply; packed arithmetic differs from the single-vector floating-point path. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var m:Matrix3D = new Matrix3D();
m.appendTranslation(10, 20, 30);
var values:Vector.<Number> = Vector.<Number>([1, 2, 3, 0, 0, 0, 99]);
m.transformVectors(values, values);
trace(values.join(','));
```

Expected trace:

```text
11,22,33,10,20,30,99
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/Matrix3DMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
