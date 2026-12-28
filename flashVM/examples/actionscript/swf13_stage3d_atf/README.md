# Stage3D compressed textures from raw ATF

[Русский](README.ru.md) · [AS3](Stage3DAtfMovie.as) · [API](../../../doc/AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) · [AGAL](../../../doc/GRAPHICS_AGAL_TEXTURE.md) · [Runner](../../../tests/avm2_stage3d_atf.cpp)

The fixture generates independent raw DXT1 ATF bytes with a prefix, uploads 2D and cube textures, checks position/endian, seven errors (invalid offset in async mode, header, face count, ordinary upload, RTT, mismatched fs, valid native v2 rejected in SWF13) and draws a green quad. It then uploads ETC1 without DXT to the same token and draws again, expecting RGBA(2,255,2,255). The runner checks all four 2×2 pixels, trace, GC and AUTO/FP11.0 engine statistics.

Prepare [ASC](../swf13_stage3d/README.md), configure FVM_RUFFLE_ASC_ROOT; in the CMake build directory:

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_atf
ctest -V -R '^flashvm_tests_avm2_stage3d_atf$'
```

Expected [trace](Stage3DAtfMovie.trace.txt). ASC and CMake are unavailable on this host; SWF execution is unverified. Native C90 path passed. Guest raw ATF tag 3 (DXT1/ETC1/PVRTC1) only; DXT5 native, GPU transfer remains unimplemented.

Third frame uses a PVRTC-only 1×1 blue texture RGBA(0,0,255,255); runner checks present_id=3 and both PVRTC ByteArray positions/endian.

Independent async regression (no ASC SDK needed): [test](../../../tests/avm2_stage3d_atf_async.cpp) generates a SWF13 closure and checks Event.TEXTURE_READY, six cube faces, ready/error order, source snapshot, GC, loss, reentrant disposal and reload. Build and run:

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_atf_async
ctest -V -R '^flashvm_tests_avm2_stage3d_atf_async$'
```

The ASC fixture above is still synchronous except for malformed async admission; it is not an async historical oracle.
