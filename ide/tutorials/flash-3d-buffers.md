# 3D in Flash 5. Pack vertices and indices

![Three four-word vertices selected by indices 0, 1 and 2](images/flash-3d-buffers.svg)

The camera exercise produced pixel pairs. Stage3D takes the output of a vertex program in clip coordinates. We will pass those coordinates straight through. This makes it possible to spot a swapped axis or a wrong stride before adding a matrix.

## 1. Prepare three records

In the ready handler from [lesson 4](flash-3d-context.md), keep the declaration of ctx. Replace everything after it with these two fragments. For now you are only uploading data.

```as3
ctx.configureBackBuffer(2, 2, 0, false);
var vb:VertexBuffer3D = ctx.createVertexBuffer(3, 4);
var p:Vector.<Number> = new Vector.<Number>();
p.push(-1,  1, 0.5, 1,
        1,  1, 0.5, 1,
       -1, -1, 0.5, 1);
vb.uploadFromVector(p, 0, 3);
ctx.setVertexBufferAt(0, vb, 0, Context3DVertexBufferFormat.FLOAT_4);
```

Read one row as X, Y, Z, W. With W = 1, the three corners are top left, top right and bottom left. Positive Y points up here. Attribute va0 starts at offset zero and reads four 32-bit words. The upload count is three vertices for twelve numbers.

## 2. Choose a face

```as3
var ib:IndexBuffer3D = ctx.createIndexBuffer(3);
var order:Vector.<uint> = new Vector.<uint>();
order.push(0, 1, 2);
ib.uploadFromVector(order, 0, 3);
```

Use uint elements for the upload to IndexBuffer3D. A fourth vertex at (1, -1, 0.5, 1) and a second triple (1, 3, 2) complete the rectangle. As an exercise, resize both allocations and uploads to four vertices and six indices. Return to one triangle before lesson 6.

## 3. Check bounds

Inspect setup in [Stage3DDrawMovie.as](../../flashVM/examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as). It deliberately adds the triple (0, 1, 9) to a second slot. `drawTriangles(indices, 0, 1)` selects only the valid face. Submitting both fails as one operation. Read [buffer ownership and limits](../../flashVM/doc/AVM2_STAGE3D_BUFFERS.md) before sharing geometry between views.

[Previous](flash-3d-context.md) · [Next](flash-3d-agal.md) · [Reference](flash-3d-api-pipeline.md) · [Русский](flash-3d-buffers.ru.md)
