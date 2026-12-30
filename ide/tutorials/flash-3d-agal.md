# 3D in Flash 6. Paint one pixel with AGAL

![A vertex reaches op and a red fragment reaches oc](images/flash-3d-agal.svg)

A Program3D combines two short programs. The vertex instruction `mov op,va0` copies the four numbers from [the buffer](flash-3d-buffers.md) to the output position. After clipping and rasterisation, `mov oc,fc0` copies a constant RGBA colour to each covered sample.

## 1. Assemble two instructions

Copy the complete private method `agal(id:int)` from [Stage3DDrawMovie.as](../../flashVM/examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) into the class from lesson 4. Import flash.utils.ByteArray and flash.utils.Endian. The method writes a little-endian AGAL1 header and a single MOV record. Argument 0 selects the vertex stage, 1 the fragment stage. Each result contains 7 + 24 bytes. [Program3D.upload](../../flashVM/doc/AVM2_PROGRAM3D_UPLOAD.md) takes the two binary arrays. The mnemonic lines above only describe their contents.

## 2. Draw and publish

Add the following to the end of ready after uploading ib. Keep the 2 × 2 configuration. The last argument of drawTriangles counts triangles.

```as3
var program:Program3D = ctx.createProgram();
program.upload(agal(0), agal(1));
ctx.setProgram(program);
var c:Vector.<Number> = new Vector.<Number>();
c.push(1, 0, 0, 1);
ctx.setProgramConstantsFromVector(Context3DProgramType.FRAGMENT, 0, c, 1);
ctx.clear(0, 0, 1, 1);
ctx.drawTriangles(ib, 0, 1);
ctx.present();
```

Pixel (0, 0) should be red. The other three remain blue, including the two sample centres on the diagonal. Try changing the four constants to (1, 1, 0, 1) and predict which pixel turns yellow. If everything stays blue, check va0, the draw count and the order of clear and draw.

## 3. Verify with a SWF

Use the original [paired test](../../flashVM/examples/actionscript/swf13_stage3d_draw/README.md) in the build directory configured in lesson 4. Check for an actual pass. Without ASC the test is skipped.

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_draw
ctest -V -R '^flashvm_tests_avm2_stage3d_draw$'
```

The runner verifies the front image, including a second event that turns (0, 0) cyan. For a separate C implementation see [graphics_draw](../../flashVM/examples/embedding/graphics_draw/README.md). Its first constant includes a quarter of green, so the first pixel there is (255, 64, 0, 255).

[Previous](flash-3d-buffers.md) · [Next](flash-3d-depth.md) · [Reference](flash-3d-api-pipeline.md) · [Русский](flash-3d-agal.ru.md)
