# DisplayObject spatial scale and rotation

[Русский](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) · [Guide](SCENE3D_CLIP.md) · [Runnable AS3 lesson](../examples/actionscript/swf10_spatial_basis/README.md)

## Syntax and versions

```actionscript
public function get scaleZ():Number
public function set scaleZ(value:Number):void
public function get rotationX():Number
public function set rotationX(value:Number):void
public function get rotationY():Number
public function set rotationY(value:Number):void
public function get rotationZ():Number
public function set rotationZ(value:Number):void
```

SWF 10, FlashVM 0.2513. The four new properties are fixed and nonenumerable; SWF 9 callers do not see them. Existing scaleX, scaleY and rotation retain the 2D implementation when there is no local spatial pose. In SWF 10 rotationZ is an alias for rotation; reading scaleZ gives 1 and rotationX/Y give 0 on a flat clip. Writing scaleZ, rotationX or rotationY promotes local affine even when assigning the default. Stage setters for the newly introduced properties throw IllegalOperationError #2071.

## Values and local matrix

Scales are signed factors (1 = 100%); angles are degrees normalized to [-180,180]. Spatial writes preserve the live Matrix3D identity and synchronize the unprojected XY affine fallback. Scale writes change only one spatial column; rotation uses the Euler product Rz*Ry*Rx on the retained scaled local directions. Both preserve translation and the fourth row. A zero scale preserves the direction for later restoration. A raw matrix is canonically decomposed with a right-handed orthogonal basis in X/Y/Z order; an odd reflection is assigned to Z, signed scales are column lengths and shear directions are retained. The angles from a raw matrix absorb Z into X at gimbal lock. Authored scalar angles/scales remain independent until an external linear coefficient changes. Translation-only raw edits preserve this state. A clone carries independent numeric coefficients, not hidden scalar authoring state.

The policy above is FlashVM's current deterministic numeric contract; exact Flash Player behavior for arbitrary shear, singular matrices, promotion at default, nonfinite arguments and angles near gimbal lock is not yet established. NaN, infinity and nonrepresentable spatial coefficients produce ArgumentError #2004 without changing the prior state. Guest Number conversion precedes the transaction.

## Example

```actionscript
clip.scaleZ = 1;
var live:Matrix3D = clip.transform.matrix3D;
clip.scaleX = -2;
clip.scaleX = 0;
clip.rotationY = 90;
clip.scaleX = -2;
trace(clip.transform.matrix3D === live, clip.scaleX, clip.rotationY);
```

```text
true -2 90
```

- [get scale C ABI](FVM_SCENE3D_CLIP_GET_SCALE.md)
- [set scale C ABI](FVM_SCENE3D_CLIP_SET_SCALE.md)
- [get rotation C ABI](FVM_SCENE3D_CLIP_GET_ROTATION.md)
- [set rotation C ABI](FVM_SCENE3D_CLIP_SET_ROTATION.md)

[Shared adapter](../src/avm2/display_spatial.cpp) · [Basis mathematics](../src/avm2/matrix3d_components.cpp) · [Native regression](../tests/avm2_scene3d_translation.cpp) · [SWF fixture](../tests/fixtures/avm2/swf10/SpatialBasisMovie.as)

Only numeric transforms are verified; Stage camera, projected visual bounds, masks and hit tests are not part of this contract.

Since 0.2514 see also [attached perspective cameras](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md): local settings and nearest-camera lookup, not perspective rasterization.

Since 0.2515 see [local Transform copying](AVM2_DISPLAYOBJECT_TRANSFORM.md): spatial matrix and color are copied without shared ownership, preserving the destination's local camera.

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization, bounds and hit testing are not yet enabled.
