# Flash 3D API. Stage3D and Context3D

![One index stream selects positions while fc0 supplies a colour](images/flash-3d-api-pipeline.svg)

**Availability.** AS3, FP11.0 / SWF 13 baseline. Import flash.display.Stage3D, flash.display3D.* and flash.events.*. All calls run on the VM owner. Creation completes asynchronously. Other calls here are synchronous. Signatures show the baseline overloads.

## Request and configure

```as3
Stage3D.requestContext3D(mode:String = "auto"):void
Context3D.configureBackBuffer(width:int, height:int, antiAlias:int,
                              enableDepthAndStencil:Boolean = true):void
Context3D.dispose(recreate:Boolean = true):void
```

Read stage.stage3Ds.length before indexing. Listen on the plane for Event.CONTEXT3D_CREATE and ErrorEvent.ERROR. Read plane.context3D on success. An unknown mode raises ArgumentError.

`AUTO` uses the policy captured when the request was queued. By default FlashVM tries hardware GLES 3 and falls back to CPU. `SOFTWARE` always selects the FlashVM CPU renderer, even if the host explicitly allows software GL for diagnostics. In that diagnostic mode a software GL context reports `Software (FlashVM GLES 3 diagnostic)`. The other [driverInfo values](flash-3d-start.md) distinguish hardware and CPU. Disposed contexts report `Disposed`.

From FP12 / SWF 23, `requestContext3DMatchingProfiles(profiles:Vector.<String>)` requires a hardware context. Install the creation listener first. Pass a nonempty vector of recognised names. FlashVM considers the first `baseline` or `baselineConstrained` entry. If neither is present or the hardware probe fails, a valid request results in ErrorEvent.ERROR. To allow CPU use, handle that event and make one ordinary AUTO request. See [Stage3D](../../flashVM/doc/AVM2_STAGE3D.md) and [profile matching](../../flashVM/doc/AVM2_STAGE3D_PROFILE_MATCHING.md).

Dimensions are 1 to 4096 pixels each, subject to a combined logical device budget of 32 MiB. Use antiAlias 0 for single sampling or 2, 4, 8 for multisampling. True adds depth and stencil. [Configuration](../../flashVM/doc/AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) replaces surfaces and resets state on success. Disposal immediately retires resources and optionally queues recreation.

## Bind data and code

```as3
createVertexBuffer(numVertices:int, data32PerVertex:int):VertexBuffer3D
createIndexBuffer(numIndices:int):IndexBuffer3D
setVertexBufferAt(index:int, buffer:VertexBuffer3D, bufferOffset:int = 0,
                  format:String = "float4"):void
createProgram():Program3D
Program3D.upload(vertexProgram:ByteArray, fragmentProgram:ByteArray):void
setProgram(program:Program3D):void
```

Counts must be positive. Vertex stride is 1 to 64 words. [Uploads](../../flashVM/doc/AVM2_STAGE3D_BUFFERS.md) copy data. Index values fit uint16. A [slot](../../flashVM/doc/AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md) from 0 to 7 supplies va0 to va7. Offset counts words within a vertex. Bind null to release the slot. The context retains selected resources. Use resources created by this exact live context.

Upload complete little-endian [AGAL1 programs](../../flashVM/doc/AVM2_PROGRAM3D_UPLOAD.md). A malformed pair raises ArgumentError and preserves the previous pair. For fc0 upload one register of four numbers with [setProgramConstantsFromVector](../../flashVM/doc/AVM2_CONTEXT3D_SET_CONSTANTS_VECTOR.md).

## Draw and publish

```as3
ctx.setDepthTest(true, Context3DCompareMode.LESS);
ctx.clear(0, 0, 1, 1, 1, 0);
ctx.drawTriangles(ib, 3, 1);
ctx.present();
```

With the program, attributes, constants, depth and two valid faces ready, this selects the second face. [drawTriangles](../../flashVM/doc/AVM2_CONTEXT3D_DRAW_TRIANGLES.md) takes an IndexBuffer3D, firstIndex in indices (default 0) and numTriangles (default -1 for all complete remaining triples). Zero validates the range without shading. Invalid ranges, missing bindings or stale resources fail without partial drawing.

Clear accepts RGBA and depth in [0,1], stencil and an optional mask. Bits 1, 2 and 4 select colour, depth and stencil respectively. Present publishes the back buffer. For two passes [select a texture](../../flashVM/doc/AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md), clear, draw, [return to back](../../flashVM/doc/AVM2_CONTEXT3D_SET_RENDER_TO_BACK_BUFFER.md) and only then sample that texture. See the [complete SWF](../../flashVM/examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as).

[Previous](flash-3d-api-camera.md) · [Next](flash-3d-api-host.md) · [Lessons](flash-3d-start.md) · [Русский](flash-3d-api-pipeline.ru.md)
