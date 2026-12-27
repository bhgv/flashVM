# ShaderFilter on a display object (SWF 10)

[Русский](README.ru.md) · [ShaderFilter reference](../../../doc/AVM2_SWF10_SHADER_FILTER.md) · [Native layer](../../../doc/PBJ_SHADER_LAYER.md)

## Why this example exists

A scene filter changes the isolated display layer rather than a BitmapData
provided by the caller. The VM copies its executable state on assignment, so
the retained renderer can run independently from the original Shader objects.
[ShaderFilterLayerMovie.as](ShaderFilterLayerMovie.as) constructs a PBJ program
in ActionScript; no compiled asset is checked in.

## Build and run

Use the rasterized JIT profile and ASC imports described in the
[ShaderJob tutorial](../swf10_shader_job/README.md); the following command
compiles the source in a temporary directory, wraps it in SWF 10 and compares
the [expected trace](ShaderFilterLayerMovie.trace.txt) in both engines, with
GC between three ticks.

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 --ticks 3 \
    flashVM/examples/actionscript/swf10_shader_filter_layer/ShaderFilterLayerMovie.as
```

## Walkthrough

1. Draw an opaque rectangle at x=2..4 in a child MovieClip. Keep the parent
   unfiltered to make BitmapData.draw(parent) capture the actual child layer.
2. Build a Shader with the gain float4 input, RGBA output and primary texture
   index 7. The program copies gain to output. Set red and construct
   ShaderFilter; then edit the public Shader to green. The constructor's
   private snapshot stays red.
3. Set leftExtension=1 and rightExtension=-1 and assign the filter list.
   The original list and filter may now be edited without affecting the layer.
   The red result covers x=1..3, including the expanded left edge.
4. Read the typed ShaderFilter from filters. The getter recreates effective
   parameters and the wire metadata, not the original Shader identity.
   Edit its public Shader to blue and reassign that Shader to its filter:
   the scene stays red until the new list is published.
5. Apply a ColorMatrixFilter after PBJ to map blue to green. Reverse the order
   to leave blue. Introducing a shader with an unbound second texture causes an
   exception before replacing the old list.
6. On the second ENTER_FRAME the old temporary objects have become
   unreachable; host GC occurred between ticks. Check the copied layer and
   pixels again, remove the filter list and verify the original red rectangle.
7. Emit a second shader using _OutCoord and SAMPLE_NEAREST. Bind an unrelated
   green image to the public ShaderInput; the primary source is the layer,
   not that image. Its transparent extension and red source pixels are
   verified before and after getter/reassignment. The reconstructed primary
   input has its declared index/channels and null input.

The pixel trace uses exact ARGB words and never a screenshot comparison.
The runner requires native JIT entries with zero interpreter fallback for the
JIT case. Cleanup disposes temporary BitmapData and removes the event listener.

## Limits

This example uses one declared RGBA texture; the current layer also supports
additional bound inputs (see the [multi-texture tutorial](../swf10_shader_filter_layer_textures/README.md)).
The finite profile supports RGB/RGBA output, an aggregate 32 KiB PBJ payload
per filter list, signed margins and device-pixel alpha coverage. It is not a
claim of historical Flash Player equality. GPU and cancellation outside actual CPU PBJ samples remain open; see the [journal](../../../doc/SWF_HOST_LIMITS.md).
