# The same SWF 13 document in three containers

[Русский](README.ru.md) · [Container and C API](../../../doc/SWF13_ZWS.md)

`ZwsMovie.as` computes a sum using a typed Vector and traces the sum; the C host checks the authored
stage dimensions. The local CMake test (with the existing ASC SDK configured)
compiles optimized and unoptimized versions, independently wraps each ABC as
FWS, CWS, and ZWS using Python's standard zlib and lzma, then loads each in both
execution modes. The test compares metadata, trace, stage bounds and real
native entries without fallback when JIT is available.

From the configured VM build directory:
```sh
cmake --build . --target flashvm_tests_avm2_zws
ctest -V -R '^flashvm_tests_avm2_zws$'
```

All SWF/ABC files live only in temporary test directories. The expected
trace is `zws 22`. The test also rejects altered sizes, invalid
properties, truncated or trailing data, invalid tags and out-of-budget input
and checks that the previous movie remains loaded.

AS3 API: Vector, Sprite and trace. C API:
[`fvm_swf_inspect`](../../../include/flashvm/swf.h#L49), [`fvm_load_memory`](../../../include/flashvm/flashvm.h#L90), [`fvm_swf_info`](../../../include/flashvm/swf.h#L53), [`fvm_swf_stage_bounds`](../../../include/flashvm/swf.h#L45),
[`fvm_swf_root`](../../../include/flashvm/swf.h#L146), [`fvm_execution_set_mode`](../../../include/flashvm/execution_mode.h#L79), [`fvm_execution_get_stats`](../../../include/flashvm/execution_mode.h#L92).
See [loading](../../../doc/SWF_LOADING.md) and [API index](../../../doc/API_INDEX.md).

To additionally verify the standalone [SWL encoder](../../../../linker/swl_encode_zws.md), build the linker and pass `--encoder /path/to/swl` to `tests/fixtures/avm2/swf13/run_zws.py` along with the same runner, ASC SDK and source. Its ZWS is tested with the other valid encodings.

## Optional strict markerless stream test

Install the native development headers and library for liblzma 5.4 or later
only on the test host. With the existing ASC SDK configured, enable the optional
oracle in the same build directory (CMake 3.10 syntax):

```sh
cmake -DFVM_TEST_ZWS_MARKERLESS=ON .
cmake --build . --target flashvm_tests_avm2_zws
ctest -V -R '^flashvm_tests_avm2_zws
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_execution_get_stats` | function | [include/flashvm/execution_mode.h:92](../../../include/flashvm/execution_mode.h#L92) |
| `fvm_execution_set_mode` | function | [include/flashvm/execution_mode.h:79](../../../include/flashvm/execution_mode.h#L79) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
| `fvm_swf_info` | function | [include/flashvm/swf.h:53](../../../include/flashvm/swf.h#L53) |
| `fvm_swf_inspect` | function | [include/flashvm/swf.h:49](../../../include/flashvm/swf.h#L49) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../../../include/flashvm/swf.h#L146) |
| `fvm_swf_stage_bounds` | function | [include/flashvm/swf.h:45](../../../include/flashvm/swf.h#L45) |
<!-- source-links:end -->

```

The [helper source](../../../tests/fixtures/avm2/swf13/markerless_encoder.c)
is compiled as C90 and links only to liblzma; no change to the player libraries.
It encodes the exact body of the freshly compiled movie with two different
sets of LZMA properties, checks that strict decoding with no marker allowed
consumes the entire stream and recovers the original bytes, then passes the
streams to the existing VM test. For each ASC optimization setting the runner
reports two additional valid cases and four malformed cases and exercises
both engines, including rollback on malformed input. With the option OFF the
runner explicitly reports that the independent markerless cases were not run.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_execution_get_stats` | function | [include/flashvm/execution_mode.h:92](../../../include/flashvm/execution_mode.h#L92) |
| `fvm_execution_set_mode` | function | [include/flashvm/execution_mode.h:79](../../../include/flashvm/execution_mode.h#L79) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
| `fvm_swf_info` | function | [include/flashvm/swf.h:53](../../../include/flashvm/swf.h#L53) |
| `fvm_swf_inspect` | function | [include/flashvm/swf.h:49](../../../include/flashvm/swf.h#L49) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../../../include/flashvm/swf.h#L146) |
| `fvm_swf_stage_bounds` | function | [include/flashvm/swf.h:45](../../../include/flashvm/swf.h#L45) |
<!-- source-links:end -->
