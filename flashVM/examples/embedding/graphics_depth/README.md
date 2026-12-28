# Depth-tested overlapping triangles in C90

[Русский](README.ru.md) · [Source](main.c) · [Depth API](../../../doc/GRAPHICS_DEPTH.md)

This original program creates a 2x2 backbuffer with D24S8, generates two MOV
AGAL1 stages and uploads three vertices and indices. It clears to transparent,
depth=1, stencil=7, selects LESS with depth writes, and draws green at z=0.5.
Then it changes all clip z values to 0.75 and draws farther red. The first
pixel must remain green and D24S8 must be 00 00 80 07. Other pixels stay clear.

Use the [C90 draw setup](../graphics_draw/README.md); from the configured build:

```sh
cmake --build . --target flashvm_examples_embedding_graphics_depth_main
./flashvm_examples_embedding_graphics_depth_main
```

Expected:

```text
depth triangle RGBA: 0 255 0 255
D24S8: 0 0 128 7
depth-fail stencil: 8
```

The [native regression](../../../tests/graphics_depth.c) checks all eight depth
comparisons, masks, discard, different W, failure rollback, budget and loss.
Stencil comparisons and actions are covered by the same native regression.

The same occluded triangle is submitted again with an increment-on-depth-fail
[stencil action](../../../doc/GRAPHICS_STENCIL.md). The stencil byte becomes 8
while green and depth 0.5 remain unchanged.
