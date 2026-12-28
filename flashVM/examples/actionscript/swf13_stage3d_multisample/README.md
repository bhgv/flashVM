# Multisample Context3D backbuffer in AS3

[Русский](README.ru.md) · [Movie](Stage3DMultisampleMovie.as) ·
[configureBackBuffer](../../../doc/AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) ·
[Depth](../../../doc/AVM2_CONTEXT3D_DEPTH.md) · [Stencil](../../../doc/AVM2_CONTEXT3D_STENCIL.md) ·
[Native equivalent](../../embedding/graphics_multisample/README.md)

The source-built SWF13 requests three asynchronous events. In each, configure
2x2 with 2x, 4x then 8x sampling; reject 1 and 16 without resizing. Create two
complementary triangles, with different depth values and stencil references.
Draw red over blue, check half-covered pixels in BitmapData, reject a batch
with one invalid index, verify the unchanged resolved image, then draw green
and repeat the two draws in an independent [multisample RTT scope](../../../doc/AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md), reject count 3, restore the preserved backbuffer and present. The [runner](../../../tests/avm2_stage3d_multisample.cpp)
checks all four front pixels and every native depth/stencil sample after
each owner event and explicit GC, independently of the guest trace.

Prepare the pinned [ASC toolchain](../swf13_stage3d/README.md), configure
FVM_RUFFLE_ASC_ROOT, then in the CMake build directory:

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_multisample
ctest -V -R '^flashvm_tests_avm2_stage3d_multisample$'
```

The runner uses AUTO and FP11.0 with interpreter and native JIT when available;
the source compiler driver exercises optimized and unoptimized builds.
[Expected trace](Stage3DMultisampleMovie.trace.txt). No compiled SWF is
checked in. The test skips explicitly without ASC; no executed SWF result
is claimed for this checkpoint.
