# Flash 3D API. Points and Graphics.drawTriangles

![A transformed point becomes a local pair in a numbered mesh](images/flash-3d-api-camera.svg)

**Availability.** AS3, SWF 10. Packages flash.geom and flash.display. Synchronous on the VM owner. The geometry calculations work independently of a Stage3D context.

For a flat-colour mesh with per-pixel depth see [BitmapData.drawMesh3D](../../flashVM/doc/AVM2_BITMAPDATA_DRAW_MESH_3D.md) · [fvm_stage3d_mesh_renderer_info](../../flashVM/doc/FVM_STAGE3D_MESH_RENDERER_INFO.md).

## Matrix3D and Utils3D

```as3
Matrix3D.transformVector(v:Vector3D):Vector3D
PerspectiveProjection.toMatrix3D():Matrix3D
Utils3D.projectVector(m:Matrix3D, v:Vector3D):Vector3D
```

Call transformVector and toMatrix3D on instances. Call projectVector on the class. Supply a projection matrix m and a point v in the same VM. Position uses xyz and ignores the input w. The returned Vector3D contains projected xyz and the transformed W before division in w. The inputs stay unchanged. The VM owns the new objects.

The implementation rounds the reciprocal and products to binary32. Zero W can produce non-finite results. Clip geometry before division. Null arguments raise TypeError #2007, incompatible values #1034 and wrong arity ArgumentError #1063 for projectVector. See [the method](../../flashVM/doc/AVM2_UTILS3D_PROJECTVECTOR.md), [implementation](../../flashVM/src/avm2/utils3d.cpp) and [matrix composition](../../flashVM/doc/AVM2_MATRIX3D_APPENDTRANSLATION.md).

## Graphics.drawTriangles

```as3
drawTriangles(vertices:Vector.<Number>, indices:Vector.<int> = null,
              uvtData:Vector.<Number> = null, culling:String = "none"):void
```

Use local XY pairs in pixels. Each triple of indices selects one triangle. Null indices consume consecutive triples of vertices. An empty index vector draws nothing. For a bitmap supply two normalized UV values per vertex or three UVT values including the interpolation weight. Culling removes clockwise faces with positive, counterclockwise faces with negative, measured with Y down before the display transform.

The method appends geometry under the current fill and copies numeric data. The bitmap stays live until rendering. Null vertices raise #2007, wrong vector types #1034 and malformed geometry or culling #2004. Degenerate triangles are skipped. A rejected call leaves previous drawing intact. See [method details](../../flashVM/doc/AVM2_GRAPHICS_DRAWTRIANGLES.md) and [native bridge](../../flashVM/src/avm2/graphics.cpp).

## Example

Inside a MovieClip with flash.geom imports, project one corner. Supply the other two in the same local coordinates. The result is a right triangle with 40-pixel legs.

```as3
var camera:PerspectiveProjection = new PerspectiveProjection();
camera.focalLength = 100;
var p:Vector3D = Utils3D.projectVector(camera.toMatrix3D(), new Vector3D(2, 0, 5));
graphics.beginFill(0x337799);
graphics.drawTriangles(Vector.<Number>([0, 0, p.x, p.y, 0, 40]));
graphics.endFill();
```

For the full exercises see [camera](flash-3d-project.md), [hit testing](flash-3d-mesh.md) and [indexed input in Stage3D](flash-3d-buffers.md).

[Next](flash-3d-api-pipeline.md) · [Lessons](flash-3d-start.md) · [Русский](flash-3d-api-camera.ru.md)
