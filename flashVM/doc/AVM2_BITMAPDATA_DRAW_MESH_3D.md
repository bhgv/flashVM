# BitmapData.drawMesh3D

[Русский](AVM2_BITMAPDATA_DRAW_MESH_3D.ru.md) · [API](API_INDEX.md) · [Stage3D](STAGE3D_RUNTIME_RENDERERS.md)

Use this FlashVM extension to render projected triangles into a live bitmap. A sloping surface can be closer on the left and farther on the right. One sort key per triangle cannot express that change. The offscreen Stage3D rasterizer compares depth at each covered pixel.

## Calling from AS3

`drawMesh3D(records:Array):Number` is an instance method of `flash.display.BitmapData` in FlashVM AVM2 from SWF 9. Use a dynamic receiver when compiling against standard Flash declarations. Adobe Flash Player does not provide this method.

Pass one dense Array of one or more consecutive records. Each record has exactly ten Numbers, in this order.

| Fields | Meaning |
| --- | --- |
| x0, y0, z0, x1, y1, z1, x2, y2, z2 | Pixel coordinates from the top left. X increases rightward, Y downward. Absolute X and Y must not exceed 1,048,576. Finite Z is in [0,1], with 0 nearest. |
| rgb | One integer from 0 to 16777215. The face is opaque. |

Depth starts at 1. Smaller or equal depth passes and writes D24. A tie favours the later triangle. The pass replaces the whole image. Uncovered pixels become transparent black, or opaque black for an opaque bitmap. For a perspective camera interpolate a remapped reciprocal distance as in [MeshProjection.raster](../../ide/as3/MeshProjection.as3).

## Result and lifetime

The return value identifies the completed batch. **1** means reference CPU, **2** software GLES3 and **3** verified hardware GLES3. **0** means rejected record data or unsupported render configuration. No partial mesh is copied on rejection. Missing arguments, null, incompatible types and disposed targets use ordinary AVM2 argument and type errors. Resource and script-work failures propagate to the caller.

Call synchronously on the display owner. The method copies vertices, charges script work and finishes readback before publishing. The caller retains the Array and BitmapData. One private device lives until VM context teardown. It uses the host's default policy on each draw, independent of Context3D planes. No asynchronous completion or cancellation is needed.

## Crossing faces

```as3
import flash.display.BitmapData;
var image:* = new BitmapData(16, 16, true, 0xffffffff);
var path:Number = image.drawMesh3D([
    0,0,0.1, 16,0,0.9, 0,16,0.1, 0xff0000,
    0,0,0.5, 16,0,0.5, 0,16,0.5, 0x0000ff
]);
trace(path, image.getPixel(2,2), image.getPixel(11,2), image.getPixel32(15,15));
```

After the path code expect `16711680 255 0`. The nearer surface changes from red to blue. The corner is transparent. Try [the viewer](../../ide/tutorials/viewer-3d.md) and compare [host counters](FVM_STAGE3D_MESH_RENDERER_INFO.md). [Implementation](../src/avm2/bitmap_mesh.cpp) · [Boundary tests](../../ide/tests/viewer3d/DesktopView.as3).
