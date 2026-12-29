# Context3D.drawToBitmapData

[Русский](AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.ru.md) · [Stage3D](AVM2_STAGE3D.md) · [Target selection](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) · [Native copy](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.md)

```actionscript
context.drawToBitmapData(destination:BitmapData):void
```

Early FP11.0 / SWF13 signature (one parameter). Call synchronously on the owner of the current configured Context3D after rendering and before present. The destination must be a live writable BitmapData of the same VM; no ownership transfer. Copy the active color target (backbuffer or selected texture face) from the top left. Clip to the smaller width and height without scaling, preserving destination pixels outside the intersection. Opaque bitmaps force copied alpha to 255. FlashVM's reference stores straight RGBA8; no automatic premultiplied-alpha conversion is claimed.

The rooted AS3 destination uses one common C snapshot/copy operation for interpreter and JIT. Source and destination bytes count in the execution work budget. A rejected operation before publication does not modify destination pixels; existing locked-picture semantics preserve its displayed snapshot until unlock. No frame is presented, target selection and depth/stencil stay unchanged. A selected texture requires its first clear before capture in the early profile.

Wrong type or null raises TypeError; a disposed/invalid BitmapData raises ArgumentError; a disposed context or missing required texture clear raises Error. Allocation and read errors propagate. The operation can be expensive in a graphics backend; this reference is CPU only. Capture after present in every historical device/profile, later AIR rectangle and destination-point overloads, GPU and Adobe color parity are not claimed. Historical API context: [AIR AS3 reference](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#drawToBitmapData()) explains current-buffer capture and the later AIR 25 optional parameters; only the early one-argument form is implemented here.

```actionscript
var image:BitmapData = new BitmapData(2, 2, true, 0);
context.drawTriangles(indices, 0, 1);
context.drawToBitmapData(image);
context.present();
```

Assume a configured and cleared target, valid bound program and indices. The [complete source fixture](../examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) exercises texture and back capture, clipping and rejected destinations. [Managed adapter](../src/avm2/stage3d_readback.cpp) · [Native contract](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.md).

[SWF26 / FP15](SWF26_SUBSET.md#preserve) allows drawing and capture without the first clear when both selection and use qualify. See the compatible D24S8 transfer rules.
