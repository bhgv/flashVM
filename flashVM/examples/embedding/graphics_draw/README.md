# Draw an indexed AGAL triangle in C90

[Русский](README.ru.md) · [Concept](../../../doc/GRAPHICS_DRAW.md) · [Source](main.c)

The program creates its own triangle and two single-MOV shaders in memory,
with no SWF, prebuilt shader, GPU, OS window or platform graphics dependency.
It uses the same device, AGAL and geometry C APIs that the AVM2 bindings use.

From the repository root with CMake 3.10 and the normal minimal profile:

```sh
ROOT="$PWD"
mkdir -p build/graphics-draw
cd build/graphics-draw
cmake "$ROOT/flashVM" -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_graphics_draw_main
./flashvm_examples_embedding_graphics_draw_main
```

Expected: `triangle RGBA: 255 64 0 255`. Only pixel (0,0) is colored;
the other three pixels remain transparent (top-left rule).

1. Build the AGAL pair from wire fields: `mov op,va0` and `mov oc,fc0`.
   The position array is explicit LE binary32 xyz/w; the index array is LE uint16.
2. [Create CPU](../../../doc/FVM_GRAPHICS_DEVICE_CREATE_CPU.md),
   [configure](../../../doc/FVM_GRAPHICS_DEVICE_CONFIGURE.md) two 2x2 surfaces,
   [clear](../../../doc/FVM_GRAPHICS_DEVICE_CLEAR.md) the back surface.
3. [Create typed](../../../doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) geometry
   and [upload](../../../doc/FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) whole elements.
   [Bind](../../../doc/FVM_GRAPHICS_VERTEX_BIND.md) the four words to va0.
4. [Create](../../../doc/FVM_GRAPHICS_PROGRAM_CREATE.md), [upload](../../../doc/FVM_GRAPHICS_PROGRAM_UPLOAD.md)
   and [bind](../../../doc/FVM_GRAPHICS_PROGRAM_BIND.md) the program.
   [Set constants](../../../doc/FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md) copies one fc0.
5. [Draw](../../../doc/FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.md) one indexed triangle.
   The owner thread synchronously clips, rasterizes, evaluates the fragment
   program and atomically replaces the back surface. The front is unchanged.
6. [Present](../../../doc/FVM_GRAPHICS_DEVICE_PRESENT.md) publishes back to front;
   [readback](../../../doc/FVM_GRAPHICS_DEVICE_READBACK.md) copies four RGBA8 pixels.
   Compare the exact oracle, then [destroy](../../../doc/FVM_GRAPHICS_DEVICE_DESTROY.md)
   on every exit. All opaque tokens expire, and failures return nonzero.

The [native pixel regression](../../../tests/graphics_draw.c) covers shared edges,
clipping, perspective varying interpolation, scissor, culling, blending,
discard and invalid second-triangle rollback. Depth/stencil and texture sampling are available in the reference path; GPU, automatic LOD and Stage composition remain open.

The second draw changes the fragment instruction to tex oc,fc0,fs0. It [creates](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.md) a 1x1 texture, [uploads](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD.md) RGBA8, [binds](../../../doc/FVM_GRAPHICS_TEXTURE_BIND.md) fs0, atomically reuploads the selected program and draws again. The exact output is `textured triangle RGBA: 23 69 103 255`. Texture, geometry and program are released by device destruction. See [AGAL tex](../../../doc/GRAPHICS_AGAL_TEXTURE.md).

The third pass [selects the output texture](../../../doc/FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.md), clears and draws into its 2x2 face, then [restores back](../../../doc/FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.md). Bind the output texture in fs0, set fc0.xy to (0.25, 0.25), clear and draw the original triangle, then present and read. The visible first pixel is `offscreen two-pass RGBA: 23 69 103 255`. The output texture is not concurrently sampled during its creation. Failure in the offscreen pass leaves the backbuffer untouched.
