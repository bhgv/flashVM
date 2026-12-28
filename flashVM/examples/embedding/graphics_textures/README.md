# RGBA8 mip/cube texture staging

[Русский](README.ru.md) · [Contract](../../../doc/GRAPHICS_TEXTURE.md) · [Source](main.c)

The C89 example uses the headless CPU provider and a 2x2 cube with a full
two-level mip chain. It uploads the 1x1 mip of face 5 and prints the
face-major storage offset. It samples direction (0,0,-1) at explicit LOD 1 with linear texel filtering. It does not create GPU objects or render triangles.

From the FlashVM component root, use a C89/C++98 toolchain and CMake:

```sh
mkdir -p build-texture
cd build-texture
cmake .. -DFVM_DEFS_FILE="$PWD/../cmake/profiles/minimal.defs" -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_graphics_textures_main
./flashvm_examples_embedding_graphics_textures_main
```

Expected: `6 faces, 2 levels, 120 bytes; last mip offset 116` and `sample RGBA8: 23 45 67 255`.
The example creates a device, allocates a texture, queries full and mip
layout, uploads a packed R,G,B,A pixel, disposes it and destroys the device.
Every failure also releases the device. All methods use the owner thread.

API: [create](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.md),
[info](../../../doc/FVM_GRAPHICS_TEXTURE_INFO.md),
[level](../../../doc/FVM_GRAPHICS_TEXTURE_LEVEL.md),
[upload](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD.md),
[dispose](../../../doc/FVM_GRAPHICS_TEXTURE_DISPOSE.md), [sampler init](../../../doc/FVM_GRAPHICS_SAMPLER_INIT.md), [sample cube](../../../doc/FVM_GRAPHICS_TEXTURE_SAMPLE_CUBE.md).
