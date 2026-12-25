# SWF 10–24 progress

[Русский](SWF13_3D_PROGRESS.ru.md) · [Roadmap R01–R25](SWF13_3D_ROADMAP.md)

## 0.2495 — first part of R03: DefineBitsJPEG4

R01 and R02 remain in progress; R03 has started. The shared
[parser](../src/swf/parser.cpp) and [AVM2 tag profile](../src/swf/avm2_profile.cpp)
admit tag 90 for SWF 10; the [bitmap decoder](../src/swf/bitmap.cpp) validates
the eight-byte header, offset and one exact zlib alpha stream after JPEG.
Embedded PNG/GIF use their own alpha, without a separate alpha stream.
A nonzero JPEG DeblockParam returns unsupported: the deblocking filter is
not implemented. For PNG/GIF the field does not apply.
AVM1 admission and the other new tags are unchanged.

The [JPEG4 test](../tests/image_codecs_swf_jpeg4.cpp) checks all truncated
resource prefixes, versions, budgets, JPEG/PNG/GIF, textured shape alpha
pixels, FWS/CWS, transactional import and JIT native entries without
fallback. Linux x86-64 player-images: JPEG4, JPEG2/3 and PNG/GIF all passed
(3/3). Physical devices, other ABIs and nonzero JPEG deblocking are unverified.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — initial audit and version admission

Base: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Series | Status | Evidence / remaining work |
| --- | --- | --- |
| R01 | In progress | Initial Linux x86-64 Release player-jit build identified stale shape-reader test calls after the SWF version parameter was introduced. Pass the original SWF 8 version explicitly to preserve the reserved-bit tests. Full baseline and other ABIs/physical devices still need a clean run. |
| R02 | In progress | AVM2 SWF 10 accepts the existing checked ABC and tag profile without requiring a Shape4 winding flag; AVM1 admission remains unchanged. Future container versions are unsupported before decompression. Versioned Player 10.0/10.1 API catalogues, domain version gates and mixed-version libraries remain open. |
| R03–R25 | Open | See the roadmap. No full SWF 10, SWF 13, Stage3D or Player 13 compatibility claim. |

The [SWF parser](../src/swf/parser.cpp) now separates the AVM2 and AVM1
admission boundaries. An accepted file still requires the existing ABC
verification and tag admission: changing the header is not a feature test.
The [ABC playback test](../tests/avm2_abc.cpp) exercises both SWF 9 and 10
with FWS/CWS, a detached movie, reload, invalid ABC and an instruction budget.
The [scalar test](../tests/avm2_scalar.cpp) checks 86 trace values for each
version, malformed methods, rejection of future versions, and native-entry
statistics. It passed in both interpreter and real native JIT on Linux x86-64,
with zero JIT fallback. The [AVM1 timeline test](../tests/swf_movieclip_timeline.cpp)
preserves rejection of an ordinary SWF 10 AVM1 movie.

Reproduction from the repository root, with CMake and Ninja installed:

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

All five selected tests passed. All 30 modified ABC and shape-test
programs were also built and passed (31 unique programs with the AVM1 timeline).
The documentation checker found stale anchors from earlier changes; the
unrelated bulk refresh is deferred to a separate change. This headless build excludes image codecs,
media and fonts; it is not a physical device or GPU validation.
