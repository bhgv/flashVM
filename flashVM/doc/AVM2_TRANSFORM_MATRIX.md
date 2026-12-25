# Transform.matrix

[Русский](AVM2_TRANSFORM_MATRIX.ru.md) · [Guide](SCENE3D_CLIP.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)

## Syntax and availability

```actionscript
import flash.geom.Matrix;

public function get matrix():Matrix
public function set matrix(value:Matrix):void
```

Local two-dimensional DisplayObject transform. Available in SWF 9 and later.
The SWF 10 profile recognizes spatial poses; null promotion is supported from
FlashVM 0.2510.

## Parameters and result

A Matrix contains a,b,c,d (dimensionless linear coefficients) and tx,ty
(translation in local parent pixels). Getter returns a new independent managed
Matrix, or null in SWF 10 if a spatial pose exists. Setter copies the six
coefficients; in SWF 10 a nonnull assignment clears any spatial pose.
The input object is not retained. Setting matrix to null in SWF 10 promotes the
current local affine to a binary32 Matrix3D, preserving an existing 3D pose.

In SWF 9, historical reads/writes do not expose the new spatial functionality
and a null assignment raises TypeError #2007. To reset a SWF 10 spatial
transform, assign null to [matrix3D](AVM2_TRANSFORM_MATRIX3D.md): the local
affine becomes identity, unlike the independent C ABI's null/null operation
which retains the affine.

## Errors, ownership and execution

Invalid data, coercion failure, allocation or script errors propagate.
The SWF 10 promotion uses the existing local affine read, which may call
property conversion callbacks, then the common transactional C API.
A nonfinite result cannot be published; ArgumentError #2004 reports invalid
spatial coefficients. The numeric transaction does not partially publish
on failure. This does not undo effects of callbacks during conversion.
The VM owns the resulting Matrix; no manual free. Owner thread only;
setter requests a redraw but does not wait on GPU or host.
A nonnull Matrix assignment detaches the live Matrix3D; subsequent changes
of that matrix no longer alter the clip. Projection, reverse scalar
synchronization and whole-Transform copying are not yet accepted.

## Example

```actionscript
var t:Transform = group.transform;
t.matrix = new Matrix(2, 3, 4, 5, 6, 7);
t.matrix = null;
trace(t.matrix == null, t.matrix3D.rawData);
t.matrix3D = null;
trace(t.matrix);
```

```text
true 2,3,0,0,4,5,0,0,0,0,1,0,6,7,0,1
(a=1, b=0, c=0, d=1, tx=0, ty=0)
```

[Read](../src/avm2/display_transform.cpp#L98) ·
[Write](../src/avm2/display_transform.cpp#L138) ·
[Promotion](../src/avm2/transform_spatial.cpp#L109) ·
[Affine-to-spatial C ABI](FVM_SCENE3D_FROM_AFFINE.md) ·
[Transaction](FVM_SCENE3D_CLIP_SET_TRANSFORM.md)
