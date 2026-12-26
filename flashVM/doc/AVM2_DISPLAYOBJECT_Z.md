# DisplayObject.z, x and y in spatial transforms

[Русский](AVM2_DISPLAYOBJECT_Z.ru.md) · [Spatial tree guide](SCENE3D_CLIP.md) · [Runnable AS3 lesson](../examples/actionscript/swf10_spatial_tree/README.md)

## Syntax and versions

```actionscript
public function get z():Number
public function set z(value:Number):void
```

SWF 10 profile, FlashVM 0.2512. The historical x and y properties are available in earlier profiles; z is a new fixed, nonenumerable property only from SWF 10. The caller's SWF version determines visibility, not the clip owner's version.

## Units, identity and side effects

Coordinates are local parent-space pixels, before perspective. Reading z on an affine clip gives zero without creating a matrix. Writing z, including zero, promotes the existing local affine to a Matrix3D, preserving its linear coefficients and translation. With a spatial pose, assignments to x, y and z change only the selected translation component (rawData indices 12, 13, 14); the live Matrix3D object remains the same. Editing its position or rawData is visible when reading the scalar properties. Spatial coefficients are binary32; 2D-only x and y still use the existing affine path. Setting transform.matrix to an affine or matrix3D to null removes the local spatial pose.

The current FlashVM finite-only spatial policy rejects NaN, infinity and values outside the binary32 range with ArgumentError #2004, retaining the previous pose. This is an explicit current implementation constraint, not a claim about all Flash Player edge cases. Number coercion runs before assignment; if a valueOf callback replaces the matrix, the currently attached pose is used. Stage.z is readable; writing it raises IllegalOperationError #2071.

## Example

```actionscript
clip.x = 10;
clip.y = 20;
clip.z = 0;
var pose:Matrix3D = clip.transform.matrix3D;
clip.z = 125;
trace(clip.transform.matrix3D === pose, pose.position);
```

```text
true Vector3D(10, 20, 125)
```

[C getter](FVM_SCENE3D_CLIP_GET_TRANSLATION.md) · [C setter](FVM_SCENE3D_CLIP_SET_TRANSLATION.md) · [Common adapter](../src/avm2/display_spatial.cpp) · [Regression](../tests/fixtures/avm2/swf10/SpatialTranslationMovie.as)

This lesson verifies numeric transforms, not projected rendering. [Rotations and scales](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) are implemented separately; camera attachment and hit tests remain open.

Since 0.2514 see also [attached perspective cameras](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md): local settings and nearest-camera lookup, not perspective rasterization.
