# 3D in Flash 4. Present the first frame

![A new clear affects the back buffer until the next present](images/flash-3d-context.svg)

A Stage3D plane sits underneath ordinary Shapes. Each plane owns a context with its own buffers. Start with a single colour so that shader or geometry errors cannot hide a missing frame.

## 1. Subscribe before requesting

Use a SWF 13 document class derived from MovieClip, attached to its main Stage. Import flash.display.*, flash.display3D.* and flash.events.* inside package. Add these members to the class and call `start3D()` once when stage is available.

```as3
private var plane:Stage3D;
private function start3D():void {
    if (!stage.stage3Ds.length) {
        trace("no Stage3D plane");
        return;
    }
    plane = stage.stage3Ds[0];
    plane.addEventListener(Event.CONTEXT3D_CREATE, ready);
    plane.addEventListener(ErrorEvent.ERROR, failed);
    plane.requestContext3D(Context3DRenderMode.AUTO);
}
private function failed(e:ErrorEvent):void {
    trace("Stage3D", e.text);
}
```

The call queues work. In a C embedding the owner must reach [fvm_stage_prepare_render](../../flashVM/doc/FVM_STAGE_PREPARE_RENDER.md) outside the handler. Keep an ordinary Shape ready for hosts offering zero planes or reporting a creation failure.

## 2. Separate drawing from presentation

```as3
private function ready(e:Event):void {
    var ctx:Context3D = plane.context3D;
    trace(ctx.driverInfo);
    ctx.configureBackBuffer(4, 3, 0, false);
    ctx.clear(1, 0, 0, 1);
    ctx.present();
    ctx.clear(0, 1, 0, 1);
}
```

All twelve visible pixels stay red. The second clear turns the working buffer green. Add a second `ctx.present()` after it to publish green. For visual inspection change 4 and 3 to 320 and 240 in your copy. If the area stays hidden, check plane.visible, its position and any opaque 2D overlay.

Compare this trace with a run using `Context3DRenderMode.SOFTWARE`. The colour sequence stays the same even if driverInfo changes. Clearing and presenting alone do not count as a triangle draw. To observe a change in [gles_draws or cpu_draws](flash-3d-api-host.md), continue to the [first shader](flash-3d-agal.md).

## 3. Repeat with the native runner

Open [Stage3DMovie.as](../../flashVM/examples/actionscript/swf13_stage3d/Stage3DMovie.as) and follow its [SWF 13 setup](../../flashVM/examples/actionscript/swf13_stage3d/README.md). Configure FVM_RUFFLE_ASC_ROOT as described there. The paired test checks the red and green images across separate callbacks and also replaces a context. The short handler above isolates the first image.

[Previous](flash-3d-mesh.md) · [Next](flash-3d-buffers.md) · [Reference](flash-3d-api-pipeline.md) · [Русский](flash-3d-context.ru.md)
