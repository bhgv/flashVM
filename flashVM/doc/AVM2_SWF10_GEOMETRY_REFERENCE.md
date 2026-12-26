# SWF 10 spatial geometry method reference

[Русский](AVM2_SWF10_GEOMETRY_REFERENCE.ru.md) · [Conceptual guide](AVM2_SWF10_GEOMETRY.md)

This indexes the implemented callable methods and constructors, not the complete Player catalog. Properties and constants are described in the guide. Unimplemented pointAt/pointTowards remain open.

## Matrix3D

- [append](AVM2_MATRIX3D_APPEND.md)
- [appendRotation](AVM2_MATRIX3D_APPENDROTATION.md)
- [appendScale](AVM2_MATRIX3D_APPENDSCALE.md)
- [appendTranslation](AVM2_MATRIX3D_APPENDTRANSLATION.md)
- [clone](AVM2_MATRIX3D_CLONE.md)
- [constructor](AVM2_MATRIX3D_CONSTRUCTOR.md)
- [decompose](AVM2_MATRIX3D_DECOMPOSE.md)
- [deltaTransformVector](AVM2_MATRIX3D_DELTATRANSFORMVECTOR.md)
- [identity](AVM2_MATRIX3D_IDENTITY.md)
- [interpolate](AVM2_MATRIX3D_INTERPOLATE.md)
- [interpolateTo](AVM2_MATRIX3D_INTERPOLATETO.md)
- [invert](AVM2_MATRIX3D_INVERT.md)
- [prepend](AVM2_MATRIX3D_PREPEND.md)
- [prependRotation](AVM2_MATRIX3D_PREPENDROTATION.md)
- [prependScale](AVM2_MATRIX3D_PREPENDSCALE.md)
- [prependTranslation](AVM2_MATRIX3D_PREPENDTRANSLATION.md)
- [recompose](AVM2_MATRIX3D_RECOMPOSE.md)
- [transformVector](AVM2_MATRIX3D_TRANSFORMVECTOR.md)
- [transformVectors](AVM2_MATRIX3D_TRANSFORMVECTORS.md)
- [transpose](AVM2_MATRIX3D_TRANSPOSE.md)

## PerspectiveProjection

- [constructor](AVM2_PERSPECTIVEPROJECTION_CONSTRUCTOR.md)
- [toMatrix3D](AVM2_PERSPECTIVEPROJECTION_TOMATRIX3D.md)

## Transform

- [getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md)
- [matrix](AVM2_TRANSFORM_MATRIX.md)
- [matrix3D](AVM2_TRANSFORM_MATRIX3D.md)

## Utils3D

- [projectVector](AVM2_UTILS3D_PROJECTVECTOR.md)
- [projectVectors](AVM2_UTILS3D_PROJECTVECTORS.md)

## Vector3D

- [add](AVM2_VECTOR3D_ADD.md)
- [angleBetween](AVM2_VECTOR3D_ANGLEBETWEEN.md)
- [clone](AVM2_VECTOR3D_CLONE.md)
- [constructor](AVM2_VECTOR3D_CONSTRUCTOR.md)
- [crossProduct](AVM2_VECTOR3D_CROSSPRODUCT.md)
- [decrementBy](AVM2_VECTOR3D_DECREMENTBY.md)
- [distance](AVM2_VECTOR3D_DISTANCE.md)
- [dotProduct](AVM2_VECTOR3D_DOTPRODUCT.md)
- [equals](AVM2_VECTOR3D_EQUALS.md)
- [incrementBy](AVM2_VECTOR3D_INCREMENTBY.md)
- [nearEquals](AVM2_VECTOR3D_NEAREQUALS.md)
- [negate](AVM2_VECTOR3D_NEGATE.md)
- [normalize](AVM2_VECTOR3D_NORMALIZE.md)
- [project](AVM2_VECTOR3D_PROJECT.md)
- [scaleBy](AVM2_VECTOR3D_SCALEBY.md)
- [subtract](AVM2_VECTOR3D_SUBTRACT.md)
- [toString](AVM2_VECTOR3D_TOSTRING.md)

Since 0.2514 see also [attached perspective cameras](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md): local settings and nearest-camera lookup, not perspective rasterization.

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization and projected object bounds remain open.

Since 0.2518 [spatial shape hits](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) use the [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md) and prepared plane. Fill paths, ordinary strokes, mask admission and scrollRect queries are supported. Exact projected object bounds, screen-dependent strokes, perspective rasterization and actual input remain open.

Since 0.2519 [projected Stage bounds](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) use the [shared C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) for getBounds(stage), getRect(stage), hitTestPoint(false) and hitTestObject. Each node is projected independently; edge-on geometry is allowed. Curve envelopes are conservative. Arbitrary target spaces, eye clipping, raster and input remain open.

Since 0.2521 [AS3 geometric input](AVM2_SPATIAL_INPUT.md) uses [own shape admission](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) and a [shared pointer ray](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md). Spatial masks, viewport, hitArea, MouseEvent.localX/Y, getObjectsUnderPoint and mouseX/Y use spatial geometry. Older properties and flat chains retain their former route; 3D drag remains open; see the later rendering section below.

Since 0.2523 [projective solid-fill rendering](AVM2_SPATIAL_RENDER.md) is integrated into direct raster and detached frame recording using the [device projection C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md). Spatial silhouettes and viewport outlines use the same path; strokes, bitmap/gradient, text and BitmapData.draw remain affine.

