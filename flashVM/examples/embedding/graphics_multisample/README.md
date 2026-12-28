# CPU reference sample storage and resolve

[Русский](README.ru.md) · [C90 source](main.c) · [Multisample concept](../../../doc/GRAPHICS_MULTISAMPLE.md)

From a configured FlashVM build, using the [native draw setup](../graphics_draw/README.md):

```sh
cmake --build . --target flashvm_examples_embedding_graphics_multisample_main
./flashvm_examples_embedding_graphics_multisample_main
```

The example owns a CPU device, configures one backbuffer pixel with four
samples and D24S8, clears each sample to an identical color/depth/stencil,
queries the active sample count, reads its packed sample attachment and
presents the ordinary resolved RGBA8 pixel. It destroys the device even
if a later operation fails.

- [Configure](../../../doc/FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.md) and [sample query](../../../doc/FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.md).
- [Clear](../../../doc/FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.md), [depth read](../../../doc/FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.md) and [present](../../../doc/FVM_GRAPHICS_DEVICE_PRESENT.md).

Expected first line: `4x resolved RGBA: 32 64 96 255`. Each sample prints
`0 0 128 23` (D24 little-endian plus S8). The [separate native regression](../../../tests/graphics_multisample.c)
draws complementary triangles, verifies fractional edge coverage and independent
depth/stencil, and checks rollback, texture-scope isolation and context loss.
