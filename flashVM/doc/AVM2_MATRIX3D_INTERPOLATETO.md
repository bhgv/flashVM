# Matrix3D.interpolateTo

[Русский](AVM2_MATRIX3D_INTERPOLATETO.ru.md) · [Guide](AVM2_SWF10_GEOMETRY.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix3D;

interpolateTo(toMat:Matrix3D, percent:Number):void
```

Native AS3 API in the tested SWF 10 profile. Interpreter and JIT use the shared implementation.

[Binding](../src/avm2/matrix3d_interpolate.cpp#L101) · [Implementation](../src/avm2/matrix3d_interpolate.cpp#L101)

## Parameters

toMat: same-context target; percent: fraction, normally 0..1. Source is the receiver.

## Purpose, result and side effects

Interpolate translation linearly and blend normalized raw rotation quaternions along the short arc. The result has unit scale; input scale influences raw quaternion extraction but scale/shear are not interpolated. Replace the receiver after a successful blend; return void. The target may be the receiver itself.

## Errors and limits

A null required matrix or vector raises TypeError #2007; a wrong object type raises #1034. The current implementation does not clamp percent. Degenerate quaternion blend returns the VM unsupported result; do not assume endpoint raw matrices are preserved for scaled inputs. Wrong argument count is #1063. Allocation and VM work-budget failures can occur, as can script exceptions during coercion.

## Ownership and execution

Instances and returned managed values belong to the current VM context and are collected when unreachable. Do not transfer live references between contexts. The call runs on the owner thread, requires no GPU and performs no device wait; argument coercion may execute script.

Since 0.2511 a mutation of a [live Matrix3D](AVM2_TRANSFORM_MATRIX3D.md)
synchronizes its owner's affine XY through the [common C ABI transaction](FVM_SCENE3D_MATRIX3D_SET.md).
Nonfinite results are rejected (#2004); failure does not publish coefficients
or affine. This does not undo side effects of argument conversion callbacks.

## Verified examples

Insert this fragment inside the document-class constructor from the linked tutorial (import the flash.geom classes used).

```actionscript
var a:Matrix3D = new Matrix3D();
var b:Matrix3D = new Matrix3D();
b.appendTranslation(10, 20, 30);
a.interpolateTo(b, 0.5);
var m:Matrix3D = a;
trace(m.position.x, m.position.y, m.position.z);
```

Expected trace:

```text
5 10 15
```

[Compiler-generated SWF 10 fixture](../tests/fixtures/avm2/swf10/InterpolationMovie.as) · [Numeric and ABC regression](../tests/avm2_matrix3d_interpolate.cpp). The linked tutorial gives ASC commands, trace comparison and both execution modes. Cases outside the tests are not claimed as accepted.

[All geometry method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)
