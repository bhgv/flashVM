# Standalone AIR movies

[Русский](AIR_RUNTIME.ru.md) · [Roadmap](AIR_COMPATIBILITY_ROADMAP.md) · [Player](SWF43_SUBSET.md)

<a id="roots"></a>
## v0.2854 — Explicit AIR roots for SWF44, SWF50 and SWF51

The embedding host selects one runtime family for one application root. The ordinary Player loader continues to reject all three versions. These are original SWF fixtures with ABC 46.16, independent of any vendor package. The SDK build, application descriptor and permissions are separate inputs for the host. A header does not grant filesystem, network or device access.

| Selector | Required SWF | Shared native ceiling |
| --- | --- | --- |
| [FVM_AIR_33_1](../include/flashvm/air.h#L19) | 44 | FP32 |
| [FVM_AIR_50](../include/flashvm/air.h#L20) | 50 | FP32 |
| [FVM_AIR_51](../include/flashvm/air.h#L21) | 51 | FP32 |

### C89 walkthrough

Include `flashvm/air.h` and the normal standard and movieclip headers. With a fresh owner context, borrowed data of size bytes and a trusted [FVM_AIRProfile](../include/flashvm/air.h#L17) profile, the following performs a dry run and then installs the movie.

```c
FVM_SWFInfo info;
FVM_Object *root = NULL;
FVM_Result status;
info.struct_size = sizeof(info);
status = fvm_air_inspect(profile, data, size, FVM_SWF_DEFAULT_LIMIT, &info);
if (status == FVM_OK) {
    status = fvm_air_load_memory(context, profile, data, size);
}
if (status == FVM_OK) {
    status = fvm_standard_install(context);
}
if (status == FVM_OK) {
    status = fvm_swf_root(context, &root);
}
if (status == FVM_OK) {
    status = fvm_movieclip_advance(context, root, 1);
}
```

Inspection is optional. It checks lengths, tag structure, ABC and linking without executing the movie. Its limit must be positive and at most [FVM_SWF_DEFAULT_LIMIT](../include/flashvm/swf.h#L15). The loader independently applies the runtime budget. Both check input and decoded length. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers an invalid selector, parameters or malformed data. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) covers budget exhaustion. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) covers mismatched profiles, unknown envelopes and unimplemented ABC versions. Preserve input until return. A failed inspection preserves info. A rejected load preserves the previous root.

The domain and clip retain the actual version. The host can lower the common Player API ceiling before loading. Further ordinary child loads still follow Player rules. No mapping is assigned to SWF45–49. AIR package extraction, application descriptor processing, encrypted envelopes, AIR-specific child and worker admission and ABC 47.16 float remain pending. See `tests/air_profiles.cpp` for direct, zlib and LZMA examples and replacement back to SWF43.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AIR_33_1` | enum constant | [include/flashvm/air.h:19](../include/flashvm/air.h#L19) |
| `FVM_AIR_50` | enum constant | [include/flashvm/air.h:20](../include/flashvm/air.h#L20) |
| `FVM_AIR_51` | enum constant | [include/flashvm/air.h:21](../include/flashvm/air.h#L21) |
| `fvm_air_inspect` | function | [include/flashvm/air.h:33](../include/flashvm/air.h#L33) |
| `fvm_air_load_memory` | function | [include/flashvm/air.h:45](../include/flashvm/air.h#L45) |
| `FVM_AIRProfile` | enum | [include/flashvm/air.h:17](../include/flashvm/air.h#L17) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../include/flashvm/movieclip.h#L167) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../include/flashvm/standard.h#L23) |
| `FVM_SWF_DEFAULT_LIMIT` | macro / define | [include/flashvm/swf.h:15](../include/flashvm/swf.h#L15) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `FVM_SWFInfo` | struct | [include/flashvm/swf.h:19](../include/flashvm/swf.h#L19) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
