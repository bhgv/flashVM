# Texture mip chains and cube faces in C90

[Русский](README.ru.md) · [API](../../../doc/GRAPHICS_TEXTURE.md) · [Device ABI](../../../doc/GRAPHICS_DEVICE.md)

[main.c](main.c) allocates real native RGBA8 storage without a window, GPU or shader. It shows different mip sizes and a row-padded source. From an existing FlashVM build (CMake 3.10, FVM_BUILD_EXAMPLES=ON):

```sh
cmake --build . --target flashvm_examples_embedding_graphics_textures_main
./flashvm_examples_embedding_graphics_textures_main
```

Expected:

```text
2D 3x2 levels=2 bytes=28
cube face=5 mip=1 offset=116 bytes=4
owned 148 bytes
disposed: 0 bytes
```

1. Create a CPU device with its normal budget. No configured color buffer is required.
2. [Create textures](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.md): 3x2 + 1x1 = 28 bytes; cube 2x2 + 1x1 = 20 bytes per face, 120 total.
3. [Upload](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_LEVEL.md) two RGBA8 rows of 12 bytes; stride is 16, source extent is 28. Four inter-row padding bytes are skipped. Separately upload one pixel to face 5, mip 1.
4. [Info](../../../doc/FVM_GRAPHICS_TEXTURE_INFO.md) and [Level](../../../doc/FVM_GRAPHICS_TEXTURE_LEVEL.md) return metadata only. The final level begins at 5*20+16=116 bytes.
5. [Dispose](../../../doc/FVM_GRAPHICS_TEXTURE_DISPOSE.md) releases both chains immediately. Device info shows zero; main always destroys the device.

The independent [mock regression](../../../tests/graphics_texture_fixture.inc) checks actual bytes, failures and device loss. No sampling, shaders, mip generation or physical GPU is claimed.
