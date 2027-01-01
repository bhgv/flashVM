# BitmapData.drawModelWire3D

[Русский](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.ru.md) · [API](API_INDEX.md) · [Viewer](../../ide/tutorials/viewer-3d.md)

FlashVM 0.2997 adds a native wireframe path to AVM2 BitmapData. The viewer can rotate an uploaded mesh with five numbers per frame, even on a CPU-only host. This is a FlashVM extension.

## Call and result

`drawModelWire3D(camera:Array):Number` uses the image's [retained geometry](AVM2_BITMAPDATA_SET_MODEL_3D.md). Supply the [drawModel3D camera](AVM2_BITMAPDATA_DRAW_MODEL_3D.md) in order, with yaw and pitch in degrees (each within ±3600), size in pixels (1–1024), centre X and Y in pixels from the top left (each within ±4096). All five values must be Numbers. The synchronous owner-thread call borrows the array and performs no guest callbacks during rasterization.

| Result | Effect |
| --- | --- |
| 3 | Hardware GLES3 completed the frame |
| 2 | Software GLES3 completed the frame |
| 1 | CPU clipped and rasterized the edges |
| 0 | Missing mesh, invalid camera or rejected draw. Pixels unchanged |

The [renderer policy](STAGE3D_RUNTIME_RENDERERS.md) selects the provider. Explicit hardware selection forbids CPU substitution. The original two-argument `drawModel3D(camera,true)` still requests GLES-only edges. The new method draws all three sides per face in opaque #7be6ed without depth testing. The background becomes transparent black or opaque black according to BitmapData transparency. An entirely offscreen model clears the frame. The CPU clips segments first and joins the endpoint pixels with one-pixel Bresenham lines. Subpixel coverage may differ from GL_LINES or antialiased Graphics.

Both paths use the existing 16,777,216-sample admission bound. Work and allocation errors propagate. The owner swaps complete RGBA scratch into the image only after successful admission and work accounting. The model stays available until replaced or disposed. The [mesh counters](FVM_STAGE3D_MESH_RENDERER_INFO.md) count completed native batches.

## Example

```as3
var image:* = new BitmapData(128, 128, true, 0);
image.setModel3D([[-1,-1,0],[1,-1,0],[0,1,0]], [[0,1,2,0xffaa44]]);
trace(image.drawModelWire3D([0,0,40,64,64]));
trace(image.getPixel(64,104));
image.dispose();
```

With CPU policy the first trace is 1. The bottom horizontal edge passes through (64,104), so the second trace is the RGB value 0x7be6ed. Disposal releases the bitmap and geometry.

## Measuring the viewer

Run `flashvm_tests_avm2_viewer3d --wire-bench FONT SWF` with the same prepared Mono font and standalone viewer SWF used by the control tests. It selects the beacon, toggles edges, warms up three drags and measures 15 more six-pixel moves. The first median covers dispatch including drawing the model. The second includes the same event, full headless stage rendering, capture and pixel checks. Each column uses process CPU milliseconds.

| Linux x86-64, CPU policy | Event | Event with capture |
| --- | ---: | ---: |
| Previous SWF, interpreter | 87.300 | 117.055 |
| Updated SWF, interpreter | 2.414 | 40.586 |
| Previous SWF, native JIT | 77.126 | 107.806 |
| Updated SWF, native JIT | 2.086 | 36.842 |

One local run of both SWFs on the same VM with the default CMake build type. The update also skips toolbar refresh on camera motion. These figures do not predict physical GPU or interactive display FPS.

[SWF renderer](../../ide/as3/MeshViewRenderer.as3) · [Adapter](../src/avm2/bitmap_model.cpp) · [Lines](../src/avm2/bitmap_model_wire.hpp) · [Clip tests](../tests/avm2_model_wire.inc) · [Budget and GLB](../tests/model_preview_glb.cpp) · [Viewer and timing](../tests/avm2_viewer3d.cpp)
