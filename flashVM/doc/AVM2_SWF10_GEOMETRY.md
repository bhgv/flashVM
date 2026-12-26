# SWF 10 spatial geometry

[Русский](AVM2_SWF10_GEOMETRY.ru.md) · [Runnable tutorial](../examples/actionscript/swf10_geometry/README.md) · [Compatibility evidence](SWF13_3D_PROGRESS.md) · [Individual method references](AVM2_SWF10_GEOMETRY_REFERENCE.md)

For spatial properties of native clips, see the [live tree guide](SCENE3D_CLIP.md) and [AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md).

## Execution and units

These native AS3 classes require a SWF 10 or later container accepted by the player. SWF 10 is the currently tested new profile. The interpreter and native CPU JIT call the same AVM2 handlers (see [native.cpp](../src/avm2/native.cpp)); there is no separate JIT implementation of the arithmetic. Use degrees for Matrix3D rotations and perspective fieldOfView, radians for Vector3D.angleBetween and the orientation components. Translation and coordinates use pixel units. Vector3D stores Number components; Matrix3D stores binary32 coefficients in four consecutive columns, with translation at indices 12, 13, 14.

All instances and returned objects belong to the VM context. References are managed by GC. New vectors, matrices and points returned by the standalone geometry classes are independent snapshots unless a method explicitly mutates its receiver. Axis constants belong to the class. No GPU or host callback is required. Native calls run on the context owner and are subject to the existing execution/GC limits. They cannot transfer live objects between contexts. The script errors described below are raised through the existing exception path.

<a id="vector3d"></a>
## Vector3D

[Native binding and signatures](../src/avm2/vector3d.cpp) · [Numeric implementation](../src/avm2/vector3d_math.cpp).

| AS3 API | Contract |
|---|---|
| new Vector3D(x=0,y=0,z=0,w=0); x,y,z,w | Create or read/write Number components. [Source](../src/avm2/vector3d.cpp#L244). |
| X_AXIS, Y_AXIS, Z_AXIS | Shared unit basis vectors; the class constant cannot be replaced. [Source](../src/avm2/vector3d.cpp#L30). |
| length; lengthSquared | Read-only Euclidean xyz norm and its square. [Source](../src/avm2/vector3d.cpp#L30). |
| clone(); toString() | Fresh coordinate copy; formatted String respectively. [Source](../src/avm2/vector3d.cpp#L286). |
| add(v); subtract(v) | New vector containing the xyz sum or difference. [Source](../src/avm2/vector3d.cpp#L286). |
| incrementBy(v); decrementBy(v) | Add or subtract xyz in place, keep w. [Source](../src/avm2/vector3d.cpp#L286). |
| dotProduct(v); crossProduct(v) | Scalar xyz dot; new xyz normal respectively. [Source](../src/avm2/vector3d.cpp#L286). |
| negate(); scaleBy(s) | Mutate xyz; preserve w. [Source](../src/avm2/vector3d.cpp#L286). |
| normalize() | Return the former length and normalize a nonzero xyz vector in place. [Source](../src/avm2/vector3d.cpp#L286). |
| distance(a,b); angleBetween(a,b) | Static xyz distance and angle in radians. [Source](../src/avm2/vector3d.cpp#L286). |
| equals(v,allFour=false); nearEquals(v,tolerance,allFour=false) | Exact or tolerance-based comparison with optional fourth component; see reference cases for nearEquals. [Source](../src/avm2/vector3d.cpp#L286). |
| project() | Divide xyz by w following IEEE arithmetic. [Source](../src/avm2/vector3d.cpp#L286). |

Wrong arity is an ArgumentError #1063, incompatible geometry arguments give TypeError #1034; missing required vector operands follow the Vector3D null error path. Read-only properties cannot be assigned. IEEE NaN, infinity and zero length require care; only the cases in the current numeric regression suite are confirmed.

<a id="matrix3d"></a>
## Matrix3D

Since 0.2511 a Matrix3D assigned to [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) is live. Mutations use the common [C ABI](FVM_SCENE3D_MATRIX3D_SET.md) in both engines; clone(), rawData and position reads remain independent copies.

[Native binding](../src/avm2/matrix3d.cpp) · [Matrix3DData](../src/avm2/matrix3d_math.hpp) · [Component methods](../src/avm2/matrix3d_component_values.cpp) · [Interpolation](../src/avm2/matrix3d_interpolate.cpp).

| API | Arguments, result and mutation |
|---|---|
| new Matrix3D(rawData=null) | Identity by default; optional `Vector.<Number>` supplies exactly 16 coefficients; null or a different length leaves identity. [Source](../src/avm2/matrix3d.cpp#L190). |
| rawData | Read a new 16-element `Vector.<Number>`; assign exactly 16 coefficients; other lengths or null leave the matrix unchanged. [Source](../src/avm2/matrix3d.cpp#L96). |
| position | Read a new Vector3D; assign its xyz to the translation column; null is ignored. [Source](../src/avm2/matrix3d.cpp#L238). |
| determinant | Read-only full 4x4 determinant. [Source](../src/avm2/matrix3d.cpp#L204). |
| clone(); identity() | New matrix copy; reset receiver to identity respectively. [Source](../src/avm2/matrix3d.cpp#L365). |
| invert(); transpose() | invert returns true and replaces matrix, false leaves singular matrix unchanged; transpose exchanges rows and columns. [Source](../src/avm2/matrix3d.cpp#L365). |
| append(m); prepend(m) | Mutate receiver, applying m after or before its current transform respectively. [Source](../src/avm2/matrix3d.cpp#L365). |
| appendScale(x,y,z); prependScale(x,y,z) | Scale in world or local space. [Source](../src/avm2/matrix3d.cpp#L306). |
| appendTranslation(x,y,z); prependTranslation(x,y,z) | Translate in world or local space. [Source](../src/avm2/matrix3d.cpp#L306). |
| appendRotation(degrees,axis,pivot=null); prependRotation(degrees,axis,pivot=null) | Rotate around axis through the optional pivot, in world or local space. [Source](../src/avm2/matrix3d.cpp#L306). |
| transformVector(v); deltaTransformVector(v) | New Vector3D for point or displacement; input w is ignored. [Source](../src/avm2/matrix3d.cpp#L365). |
| transformVectors(input,output) | Consume packed xyz triples in a `Vector.<Number>` and write output, growing a short nonfixed vector. [Source](../src/avm2/matrix3d.cpp#L266). |
| decompose(style=Orientation3D.EULER_ANGLES) | Return a new `Vector.<Vector3D>` with translation, rotation and scale snapshots. [Source](../src/avm2/matrix3d_component_values.cpp#L105). |
| recompose(parts,style=Orientation3D.EULER_ANGLES) | Read the first three typed components and reconstruct; short or null component entries yield false without replacing matrix. [Source](../src/avm2/matrix3d_component_values.cpp#L105). |
| Matrix3D.interpolate(a,b,t); interpolateTo(b,t) | Return a fresh matrix or update receiver. Interpolate translation and normalized raw rotation along the short arc; see restrictions below. [Source](../src/avm2/matrix3d_interpolate.cpp#L101). |

The full method arity and validation are defined in the linked binding. Null required operands raise #2007, incompatible types #1034, wrong argument count #1063. Short fixed destination buffers cannot expand (#1126). Invalid orientation spelling is #2187. Zero requested scale and non-unit quaternion inputs use the checked cases in the implementation. A zero scale in recompose can produce a singular matrix. The current decomposition removes shear and perspective and assigns odd reflection to Z. Interpolation does not interpolate scale or shear; its numeric references include a later Player example. `Matrix3D.pointAt` and other unlisted APIs remain open.

<a id="perspective"></a>
## PerspectiveProjection and Utils3D

[PerspectiveProjection binding](../src/avm2/perspective.cpp) · [Utils3D](../src/avm2/utils3d.cpp).

| API | Arguments, result and mutation |
|---|---|
| new PerspectiveProjection() | Create standalone camera, angle 55 degrees, width 500 pixels, center (250,250). [Source](../src/avm2/perspective.cpp#L230). |
| fieldOfView | Number in the open interval (0,180) degrees; changes focalLength. Invalid limits produce #2182. [Source](../src/avm2/perspective.cpp#L272). |
| focalLength | Positive Number in pixels; changes angle. Invalid limits produce #2186. [Source](../src/avm2/perspective.cpp#L272). |
| projectionCenter | Read or set a copied Point; null raises #2007. [Source](../src/avm2/perspective.cpp#L243). |
| toMatrix3D() | New homogeneous projection matrix with depth in w; the display center is not applied here. [Source](../src/avm2/perspective.cpp#L341). |
| Utils3D.projectVector(matrix,point) | Transform and divide xyz by homogeneous w; return new Vector3D with w retaining depth. [Source](../src/avm2/utils3d.cpp#L109). |
| Utils3D.projectVectors(matrix,input,screen,uvt) | Read xyz triples; fill xy pairs and update only T in UVT triples with reciprocal w. Short nonfixed outputs grow; existing extra values remain. [Source](../src/avm2/utils3d.cpp#L109). |

No graphics backend is required. The numeric camera can be standalone or [attached to a clip or Stage](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) since 0.2514. [DisplayObject.x/y/z translation](AVM2_DISPLAYOBJECT_Z.md) is connected since 0.2512. [Spatial scales and angles](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) are connected since 0.2513. Projected bounds/hit tests, GPU drawing and `Utils3D.pointTowards` require further work. Preserve actual typed buffers and handle execution or allocation errors. For reproducible compilation and four execution variants follow the tutorial.

Since 0.2515 see [local Transform copying](AVM2_DISPLAYOBJECT_TRANSFORM.md): spatial matrix and color are copied without shared ownership, preserving the destination's local camera.

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization and projected object bounds remain open.

Since 0.2518 [spatial shape hits](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) use the [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md) and prepared plane. Fill paths, ordinary strokes, mask admission and scrollRect queries are supported. Exact projected object bounds, screen-dependent strokes, perspective rasterization and actual input remain open.

Since 0.2519 [projected Stage bounds](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) use the [shared C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) for getBounds(stage), getRect(stage), hitTestPoint(false) and hitTestObject. Each node is projected independently; edge-on geometry is allowed. Curve envelopes are conservative. Arbitrary target spaces, eye clipping, raster and input remain open.

Since 0.2521 [AS3 geometric input](AVM2_SPATIAL_INPUT.md) uses [own shape admission](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) and a [shared pointer ray](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md). Spatial masks, viewport, hitArea, MouseEvent.localX/Y, getObjectsUnderPoint and mouseX/Y use spatial geometry. Older properties and flat chains retain their former route; 3D drag remains open; see the later rendering section below.

[Graphics.drawPath and cubic paths](AVM2_GRAPHICS_DRAWPATH.md) use the shared retained C ABI and version gates. SWF 13 playback remains gated.

Since 0.2523 [projective solid-fill rendering](AVM2_SPATIAL_RENDER.md) is integrated into direct raster and detached frame recording using the [device projection C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md). Spatial silhouettes and viewport outlines use the same path; strokes, bitmap/gradient, text and BitmapData.draw remain affine.
