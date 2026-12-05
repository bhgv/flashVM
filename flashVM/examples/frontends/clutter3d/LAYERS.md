# Retained MovieClip layers in Clutter3D

[Русская версия](LAYERS.ru.md) · [Clutter3D host](README.md) · [Host layer API](../../../doc/HOST_LAYERS.md)

The `flashvm_example_clutter3d_layers` desktop has four FlashVM `MovieClip`
instances. The desktop and left and right rails stay fixed. Drag the floating
window with the primary mouse button and scale it with the wheel. The renderer keeps each clip's local
RGBA texture. Translation, scaling and layer opacity change Clutter's actor
state, and Cogl composites the textures in Flash depth order. FlashVM continues
to handle input in stage coordinates.

## Mark a clip in ActionScript

Set both fields on each direct child of the stage in the first profile. Choose
a local rectangle large enough for all its descendants and their strokes. The
root's own drawing should be in a separate marked clip, such as a desktop.

```actionscript
panel.hostLayerWidth = 220;
panel.hostLayerHeight = 148;
panel.hostLayerOpacity = 84;
panel._x = 145;
panel._y = 88;
```

The width and height are integer pixels from 1 to 4096, with a local origin of
`(0, 0)`. `hostLayerOpacity` is optional and ranges from 0 to 100. It applies to
the entire texture in the layer compositor. Flash `_alpha` still affects the
clip's actual paints, including overlap between its shapes. Set `_alpha` for
opacity that must apply in Flash Player, the software compositor and the layer
compositor. `hostLayerOpacity` has no effect in the full-frame software path.

## Build and run

Prepare the selected Clutter/Cogl SDK using the [SDK guide](../../../external/clutter3d/README.md).
From the `flashVM/` component directory, build and launch the demo:

```sh
cmake -S . -B build-clutter -DFVM_BUILD_EXAMPLES=ON -DFVM_EXAMPLE_CLUTTER3D=ON \
  -DFVM_CLUTTER3D_SDK=/absolute/clutter3d-sdk
cmake --build build-clutter --target flashvm_example_clutter3d_layers
./build-clutter/examples/frontends/flashvm_example_clutter3d_layers
```

Use `--smoke` with an X11 display to check the four initial texture uploads,
move/scale/fade with zero repeat uploads, actor-to-stage hit coordinates and
one blended pixel read back from the stage. An Xvfb/Mesa run covers this path
with software GL. Profile speed and GPU use on the actual device.

[`layers.c`](layers.c) builds the scene and routes stage input to FlashVM.
[`layer_view.c`](layer_view.c) uploads changed revisions and updates the actors.
The ordinary renderer receives scenes with authored masks, advanced blends,
filters, numbered levels or artwork beyond the declared rectangle. This profile
also needs every direct stage child to be marked and the root's own drawing to
be empty. Nested content is captured inside its direct parent's texture.
