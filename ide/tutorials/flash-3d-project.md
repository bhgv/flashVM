# 3D in Flash 2. Project a point

![The same X at two depths shares one focal distance](images/flash-3d-project.svg)

A sign is easiest to model around a local origin. Moving it should change the transform once, without rewriting every corner. Work in a copy of [GeometryTutorial.as](../../flashVM/examples/actionscript/swf10_geometry/GeometryTutorial.as). The following fragments go in the document constructor with the existing flash.geom imports.

## 1. Locate a corner

```as3
var m:Matrix3D = new Matrix3D();
m.appendScale(2, 3, 1);
m.appendTranslation(10, -5, 2);
var p:Vector3D = new Vector3D(1.25, 2.5, 3);
var world:Vector3D = m.transformVector(p);
trace("world", world.x, world.y, world.z);
```

The identity matrix leaves the point alone. Scale gives (2.5, 7.5, 3). Translation then gives (12.5, 2.5, 5). Swap the two calls and even the displacement is scaled. This is worth checking before debugging the camera.

## 2. Give the point a screen position

```as3
var camera:PerspectiveProjection = new PerspectiveProjection();
camera.focalLength = 100;
var q:Vector3D = Utils3D.projectVector(camera.toMatrix3D(), world);
trace("screen", q.x, q.y, q.w);
```

Here the camera sits at the origin and looks along positive Z. The horizontal offset is 100 × 12.5 / 5 = 250 pixels. The vertical offset is 50. The returned W is 5. For a 640 × 360 view centred at (320, 180), draw at (570, 230) by adding that centre once.

## 3. Move the sign away

Set `world.z = 10` before projection. Predict (125, 25) and draw a dot at (445, 205). If your dots coincide, check that the call uses world and runs again after the edit. For this camera reject points very close to or behind Z = 0. For a face crossing that plane, clip its edges in camera space before division.

To check the reverse transform use `var back:Matrix3D = m.clone();` and call `back.transformVector(world)` only if `back.invert()` succeeds. The original, unchanged world point should recover (1.25, 2.5, 3) within rounding error. See [inversion](../../flashVM/doc/AVM2_MATRIX3D_INVERT.md).

[Previous](flash-3d-start.md) · [Next](flash-3d-mesh.md) · [Reference](flash-3d-api-camera.md) · [Русский](flash-3d-project.ru.md)
