# 3D in Flash 7. Make the nearer face win

![Depth decreases twice and rejects the final red fragment](images/flash-3d-depth.svg)

Put a green triangle in front of a red one. Draw the red triangle again at the end. If green survives, you have a useful test of occlusion that a single draw cannot give you.

## 1. Allocate depth before binding

In [lesson 5](flash-3d-buffers.md) change the initial call to `ctx.configureBackBuffer(2, 2, 0, true);`. A successful configuration resets the pipeline, so keep it before all bindings. This allocates D24S8, with 24 bits for depth and 8 for stencil.

Copy the methods uploadPosition and color from [Stage3DDrawMovie.as](../../flashVM/examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) into the class. The first writes the same Z into all three vertices. The second writes (r, g, 0, 1) to fc0.

## 2. Compare at the same sample

Keep everything through `ctx.setProgram(program)` in [lesson 6](flash-3d-agal.md). Replace the remainder of ready with the following code.

```as3
ctx.setDepthTest(true, Context3DCompareMode.LESS);
ctx.clear(0, 0, 1, 1, 1, 0);
uploadPosition(vb, 0.75);
color(ctx, 1, 0);
ctx.drawTriangles(ib, 0, 1);
uploadPosition(vb, 0.25);
color(ctx, 0, 1);
ctx.drawTriangles(ib, 0, 1);
uploadPosition(vb, 0.75);
color(ctx, 1, 0);
ctx.drawTriangles(ib, 0, 1);
ctx.present();
```

Depth starts at 1. At (0, 0) the first red sample stores 0.75 and the green sample stores 0.25. The last 0.75 fails LESS. The result is one green pixel on blue. Clearing between draws would erase the evidence.

## 3. Break the test deliberately

Change the first argument of setDepthTest to false. Comparison still runs but successful draws no longer update depth. Every sample compares against 1, so red wins. Restore true before moving on. See [depth and clear masks](../../flashVM/doc/AVM2_CONTEXT3D_DEPTH.md) or inspect the independent [C depth example](../../flashVM/examples/embedding/graphics_depth/README.md), which also exercises stencil operations.

[Previous](flash-3d-agal.md) · [Next](flash-3d-recover.md) · [Reference](flash-3d-api-pipeline.md) · [Русский](flash-3d-depth.ru.md)
