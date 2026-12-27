# Additional textures in a scene ShaderFilter (SWF 10)

[Русский](README.ru.md) · [ShaderFilter reference](../../../doc/AVM2_SWF10_SHADER_FILTER.md) · [Retained layer](../../../doc/PBJ_SHADER_LAYER.md)

## Introduction

A scene shader may sample assets other than the isolated display layer.
Unlike the primary source (always the first declared texture), the other
textures must be bound to finite images or packed cells. This example
constructs an original PBJ program in AS3, captures two additional inputs,
and follows their lifetime from assignment through render, getter, edit,
reassignment and garbage collection. No SWF or PBJ binary is committed.

## Build and run

Use the rasterized JIT profile and ASC imports described in the
[ShaderJob tutorial](../swf10_shader_job/README.md). Build the
`flashvm_tests_avm2_timeline` target with CMake 3.10, then run:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 --ticks 3 \
    flashVM/examples/actionscript/swf10_shader_filter_layer_textures/ShaderFilterLayerTexturesMovie.as
```

This compiles [the source](ShaderFilterLayerTexturesMovie.as) temporarily
and verifies [the trace](ShaderFilterLayerTexturesMovie.trace.txt) with
both ASC optimization settings, interpreter and JIT.

## Walkthrough

1. Draw a two-pixel green source. Declare primary wire index 7 first,
   RGBA secondary index 2 next and scalar index 19 last. Emit nearest
   sampling of index 2. Wire index is not declaration order.
2. Bind a red/blue BitmapData to the secondary and a one-cell Number
   Vector to the scalar. Construction of ShaderFilter snapshots the
   descriptors, not live pixel contents. Change red to yellow before
   assignment and set rightExtension=1.
3. Assign the list. The owner copies all additional cells, including the
   unused scalar. Dispose the source bitmap and edit the vector. The
   renderer produces yellow, blue and one transparent extended pixel;
   its retained record contains no managed image reference.
4. Read the typed filter. The primary is unbound, the secondary has
   width=2, height=1 and a new 32-byte LE ByteArray. The scalar is
   reconstructed as a separate ByteArray containing 0.25.
5. Change the first pixel to cyan in the getter ByteArray. Until
   reassignment the scene remains yellow/blue. Assign the returned
   filter; it becomes cyan/blue. A later write to the getter cannot
   change the assigned pixels.
6. Try an assignment with the scalar unbound. The ArgumentError leaves
   the previous list and all pixels intact. The host collects garbage
   between ticks; on the second frame the scene getter and raster still
   return the retained data. Clear the list to see the green geometry.

## API and current limits

- [ShaderFilter](../../../doc/AVM2_SWF10_SHADER_FILTER.md) and
  [ShaderInput snapshot semantics](../../../doc/AVM2_SWF10_SHADER_JOB.md).
- [Native texture table](../../../doc/FVM_PBJ_FILTER_TEXTURE_SET_INIT.md)
  and [zero-border sampling](../../../doc/FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.md).

The new managed profile retains 1–4-channel additional texture snapshots
inside the existing aggregate 32 KiB code, uniform and packed-texture
limit per list. The format uses finite LE binary32 cells; getter returns
ByteArrays rather than original input identity/type. GPU, historical
Player parity and cancellation outside actual CPU PBJ samples remain open.
See [compatibility journal](../../../doc/SWF_HOST_LIMITS.md).
