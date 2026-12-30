# 3D in Flash 3. Build a clickable face

![Opposite windings and two probes before and after culling](images/flash-3d-mesh.svg)

Treat the four corners of a projected sign as local XY pairs. This path lets the display list answer a mouse hit test. In [GraphicsTrianglesTutorial.as](../../flashVM/examples/actionscript/swf10_graphics_triangles/GraphicsTrianglesTutorial.as) we first use exact pixel coordinates to isolate the geometry from the camera.

## 1. Share two corners

```as3
var xy:Vector.<Number> = Vector.<Number>([0,0, 80,0, 0,80, 80,80]);
var order:Vector.<int> = Vector.<int>([0,1,2, 1,2,3]);
var face:Shape = new Shape();
addChild(face);
face.graphics.beginFill(0x337799);
face.graphics.drawTriangles(xy, order);
face.graphics.endFill();
trace(face.hitTestPoint(10, 10, true), face.hitTestPoint(70, 70, true));
```

Read indices as corner numbers. Corner 2 uses entries 4 and 5 in xy. The diagonal from 1 to 2 belongs to both triangles. With the shape at stage origin both probes hit. The final true asks for a shape test, so the bounding box alone cannot make this test pass.

## 2. Make one half vanish

Replace the draw with `face.graphics.drawTriangles(xy, order, null, "positive");` and run again. In local coordinates with Y increasing downwards, 0 → 1 → 2 is clockwise. Positive culling discards it. Expect false at (10, 10) and true at (70, 70). The [complete example](../../flashVM/examples/actionscript/swf10_graphics_triangles/README.md) places the second shape 100 pixels to the right, so it adds 100 to the probe X values too.

## 3. Connect the camera

Replace each XY pair with the x and y returned by [the projection](flash-3d-project.md) for that corner. Place the Shape at the chosen centre. For a solid double-sided sign restore the default culling. For consistent clockwise winding use indices 0,1,2 and 1,3,2.

To animate, calculate the new pairs, call `face.graphics.clear()` and repeat the fill and draw. Editing the input vector alone leaves the old drawing intact. If two signs cross, display order still selects which Shape goes on top. The next lessons introduce per-pixel depth.

[Previous](flash-3d-project.md) · [Next](flash-3d-context.md) · [Reference](flash-3d-api-camera.md) · [Русский](flash-3d-mesh.ru.md)
