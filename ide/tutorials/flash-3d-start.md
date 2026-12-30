# 3D in Flash 1. Which path draws the scene?

![One square as points, two faces and a depth-tested surface](images/flash-3d-start.svg)

Suppose you want a road sign that gets smaller as it recedes. You can already check the camera with one point. To draw the sign, connect four projected corners. When two signs cross and the front one must hide part of the other, a depth buffer becomes useful. The next seven lessons build up to that test.

Open the [sailboat and beacon workshop](viewer-3d.md) to turn the sample models in the IDE straight away. It runs without ASC.

## 1. Choose a starting program

For the maths, open [GeometryTutorial.as](../../flashVM/examples/actionscript/swf10_geometry/GeometryTutorial.as). It prints where a point lands. It makes no marks on the stage. For a clickable sign, open [GraphicsTrianglesTutorial.as](../../flashVM/examples/actionscript/swf10_graphics_triangles/GraphicsTrianglesTutorial.as). Its Shape lives in the ordinary display list. Both examples target SWF 10.

For a mesh with a vertex program, fragment program and depth test, open [Stage3DDrawMovie.as](../../flashVM/examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as). It uses the Stage3D API introduced with SWF 13. The small test image is deliberate. You can account for every pixel before increasing the resolution.

For a quick Linux check without an external AS3 compiler, go to [the sailboat and beacon test](flash-3d-api-host.md). One Stage3D context draws both models and the test checks colour and depth at every pixel.

## 2. Run the first check

Follow the [geometry build instructions](../../flashVM/examples/actionscript/swf10_geometry/README.md) once to prepare the runner and pinned ASC compiler. From the repository root run the following command on the unchanged document class. The runner compiles the source, wraps the ABC in a SWF and compares the trace with the expected values.

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_geometry/GeometryTutorial.as
```

Find `screen 250 50 5` in the [expected trace](../../flashVM/examples/actionscript/swf10_geometry/GeometryTutorial.trace.txt). In lesson 2 you will calculate all three values by hand. Keep the original file for regression tests and edit a copy for experiments.

## 3. Check what actually renders

Try the same SWF twice. In the [creation handler](flash-3d-context.md) print `trace(plane.context3D.driverInfo)`. Start with `Context3DRenderMode.AUTO`. With the default host policy FlashVM tries to draw two overlapping triangles through EGL and OpenGL ES 3. It reads a pixel to check both colour and depth. A working hardware driver enables `OpenGL ES 3 (FlashVM hybrid)`. If there is no suitable device you get `Software (FlashVM CPU RGBA8)`.

Now request `Context3DRenderMode.SOFTWARE`. This selects the CPU directly. Keep the error listener in both versions. If both runs report CPU, check the device with [flashvm_stage3d_probe](../../flashVM/doc/STAGE3D_GLES.md). This utility also works without a SWF.

The [driver label](../../flashVM/src/avm2/stage3d_members.cpp) describes the context. To find out who drew your triangles, check [the host counters](flash-3d-api-host.md) before and after the draw. A hybrid context can use the CPU for some operations.

[Next](flash-3d-project.md) · [Reference](flash-3d-api-camera.md) · [Русский](flash-3d-start.ru.md)
