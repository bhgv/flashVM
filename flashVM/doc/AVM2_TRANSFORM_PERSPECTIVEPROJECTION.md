# Transform.perspectiveProjection

[Русский](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_attached_projection/README.md) · [C89 tutorial](../examples/embedding/scene3d_projection/README.md)

Since 0.2514 this fixed, nonenumerable property is visible from SWF 10 onward, not in SWF 9. Values are `flash.geom.PerspectiveProjection` or null.

## Syntax

```actionscript
var camera:PerspectiveProjection = clip.transform.perspectiveProjection;
clip.transform.perspectiveProjection = new PerspectiveProjection();
clip.transform.perspectiveProjection.fieldOfView = 90;
clip.transform.perspectiveProjection = null;
```

[Read/write implementation](../src/avm2/perspective.cpp) · [Transform dispatch](../src/avm2/display_transform.cpp) · [Shared C ABI](../src/capi/scene3d_projection.cpp).

## Values and ownership

| Object | Default local camera |
|---|---|
| Standalone PerspectiveProjection | Angle 55°, width 500, center (250,250). |
| Stage | Independent camera: width 500, angle 55°, center (250,250). |
| Context document root | Angle 55°, center at half the authored frame width and height. |
| Ordinary clip | null until a camera is assigned. |

For a clip/root, width comes from the authored SWF extent, or the host width when noScale is active and a viewport is known. Without a canonical frame the fallback is 500. This is the current staged C ABI policy; exact compatibility of all scale modes and resize cases is not yet verified.

- Assignment copies three numeric parameters, not object identity. Assigning a camera does not promote the matrix to 3D.
- Two reads of an existing camera give **different live proxies** of the same target. A write through one is visible through the other. Mutating the standalone source after assignment does not change the clip.
- projectionCenter is a new Point copy; editing its x/y has no effect unless the Point is assigned back.
- After null, an old proxy of an ordinary clip retains its last observed numeric settings; its writes do not recreate the camera. A new assignment to the same clip is visible to the old proxy. On Stage/root, null restores the implicit default.
- toMatrix3D() returns an independent matrix, not bound to Transform; the numeric matrix excludes the display center.

## Errors

An invalid angle (outside (0,180) or nonrepresentable focus) raises ArgumentError #2182; invalid focal distance #2186. This profile requires finite center coordinates; invalid center gives #2004, null #2007, wrong type #1034. A failed write preserves the camera. Finite-only validation also applies to standalone values; this is an explicit state-preserving policy pending further Flash edge-case evidence.

## Threads, JIT and limits

Both engines invoke the same native path; no duplicated camera arithmetic. A proxy retains the clip using a traced GC edge, not a pin; the clip does not retain proxies. Owner thread only. Nearest-camera lookup does not yet change globalToLocal, rasterization, bounds or hit testing; this property does not complete Stage3D.

## C ABI

- [fvm_scene3d_projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.md)
- [fvm_scene3d_projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.md)
- [fvm_scene3d_clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.md)
- [fvm_scene3d_clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.md)
- [fvm_scene3d_clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md)
Since 0.2515 see [local Transform copying](AVM2_DISPLAYOBJECT_TRANSFORM.md): spatial matrix and color are copied without shared ownership, preserving the destination's local camera.

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization, bounds and hit testing are not yet enabled.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_clip_get_projection` | function | [include/flashvm/scene3d.h:305](../include/flashvm/scene3d.h#L305) |
| `fvm_scene3d_clip_resolve_projection` | function | [include/flashvm/scene3d.h:327](../include/flashvm/scene3d.h#L327) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_projection_from_focal` | function | [include/flashvm/scene3d.h:61](../include/flashvm/scene3d.h#L61) |
| `fvm_scene3d_projection_to_camera` | function | [include/flashvm/scene3d.h:53](../include/flashvm/scene3d.h#L53) |
<!-- source-links:end -->
