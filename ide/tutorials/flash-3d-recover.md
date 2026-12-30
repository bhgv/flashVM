# 3D in Flash 8. Rebuild after device loss

![The same Stage3D plane retains its position while resources change](images/flash-3d-recover.svg)

Imagine a scene that works until its first device loss. The Stage3D object can stay in place while every buffer, shader and texture you saved belongs to a retired device. Keep a recipe for rebuilding the scene.

## 1. Separate source data from live handles

Keep positions, indices, texture sources and AGAL bytes or their generators in ordinary AS3 objects. Move the body of ready after the declaration of ctx into `private function buildFrame(ctx:Context3D):void`. This will configure the fresh surface, upload everything and present [the depth test](flash-3d-depth.md).

## 2. Trigger one replacement

Keep the original event subscriptions from [lesson 4](flash-3d-context.md). Replace ready and add two fields. Set the flag before disposing to avoid an endless cycle of creation and loss.

```as3
private var last:Context3D;
private var replaceOnce:Boolean = true;
private function ready(e:Event):void {
    var ctx:Context3D = plane.context3D;
    if (ctx == null || ctx === last) return;
    if (last != null) trace("previous", last.driverInfo);
    buildFrame(ctx);
    last = ctx;
    if (replaceOnce) {
        replaceOnce = false;
        ctx.dispose(true);
    }
}
```

The first surface is released immediately. At a later render boundary expect `previous Disposed` and the rebuilt green-on-blue frame. Repeated requests may also announce the same live context. The identity guard is appropriate for this static picture. Run animation updates separately.

Put `trace(ctx.driverInfo)` just before `buildFrame(ctx)`. Recreation keeps the original renderer policy and probes again for AUTO. If hardware is no longer available, an ordinary AUTO request can now select the CPU. Compare [draw counters](flash-3d-api-host.md) only within one generation.

## 3. Test the host path and stop

In a separate run disable replaceOnce and ask the host to call [fvm_stage3d_lose](../../flashVM/doc/FVM_STAGE3D_LOSE.md) on plane zero after the first frame. The next creation handler should rebuild without another AS3 request. Inspect lossZero and lossOne in [the three-plane test](../../flashVM/examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) to see how another plane keeps drawing.

On shutdown stop frame updates, remove both listeners, release live resources and call `plane.context3D.dispose(false)` if the context still exists. Clear last and any saved handles. If the screen stays blank after replacement, check the error event and make sure no old buffer reached setVertexBufferAt. The [host reference](flash-3d-api-host.md) shows how to verify the visible colour.

[Previous](flash-3d-depth.md) · [IDE workshop](viewer-3d.md) · [Reference](flash-3d-api-host.md) · [Русский](flash-3d-recover.ru.md)
