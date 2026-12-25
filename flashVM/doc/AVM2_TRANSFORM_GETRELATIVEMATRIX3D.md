# Transform.getRelativeMatrix3D

[Русский](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.ru.md) · [Guide](SCENE3D_CLIP.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)

## Syntax and availability

```actionscript
import flash.display.DisplayObject;
import flash.geom.Matrix3D;

public function getRelativeMatrix3D(relativeTo:DisplayObject):Matrix3D
```

SWF 10 profile, FlashVM 0.2509. Before SWF 10 the member is absent and a late
call raises ReferenceError #1069. A bound method has length 1.

## Parameter and result

relativeTo is a nonnull DisplayObject in the same context. A fresh Matrix3D
maps receiver-local coordinates to relativeTo-local coordinates, without
camera projection. It uses both live native ancestor chains, including the
scrollRect content origins. If neither source nor its ancestors has an authored
pose, the method returns null.

## Errors and limits

One required argument; wrong count raises ArgumentError #1063, wrong type
TypeError #1034, null TypeError #2007, and singular target or invalid transform
ArgumentError #2004. C ABI calculation and allocation failures can propagate.
The result is managed by the current context and GC. The method does not
mutate either pose, but affine reads may execute script; the graph is not
frozen. Owner thread only, no graphics-device wait. Precise mixed Stage/Loader
rules, original Player scrollRect semantics, projected rendering and full
Player parity remain unverified.

## Example

```actionscript
var relative:Matrix3D = item.transform.getRelativeMatrix3D(this);
if (relative != null)
{
    trace(relative.position);
}
```

```text
Vector3D(55, 27, 100)
```

[C ABI](FVM_SCENE3D_CLIP_RELATIVE_POSE.md) · [Adapter](../src/avm2/transform_spatial.cpp#L141)
