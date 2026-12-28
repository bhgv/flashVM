# SWF 13: FWS, CWS and bounded ZWS (R11)

[Русский](SWF13_ZWS.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) · [Source tutorial](../examples/actionscript/swf13_zws/README.md)

## Wire representation

The first eight bytes have the original SWF meanings: three-byte magic,
version byte and little-endian UI32 decoded FileLength, including the
eight-byte header. Starting with SWF 13, ZWS has an additional UI32 compressed
stream length, then five LZMA1 properties and the exact raw compressed stream.
The compressed length excludes the properties and the first 12 bytes; it is
not the decoded length. ZWS is neither an XZ nor an LZMA-alone file.

## Common C API

- [`fvm_swf_inspect`](../include/flashvm/swf.h#L49) validates the container and tags in temporary memory.
- [`fvm_load_memory`](../include/flashvm/flashvm.h#L90) accepts borrowed bytes, normalizes them to owned FWS
  and replaces the previous movie only after admission succeeds.
- [`fvm_swf_info`](../include/flashvm/swf.h#L53), [`fvm_swf_stage_bounds`](../include/flashvm/swf.h#L45) and [`fvm_swf_root`](../include/flashvm/swf.h#L146) use the
  same canonical movie. No separate paths for interpreter and JIT.

The existing 64 MiB default or configured SWF loading limit bounds the
declared output; ZWS input must also fit this limit. No SDK dictionary
is separately allocated. Probability table allocation is charged against
the remaining budget during decode, and released before tag parsing.
Invalid props, inconsistent lengths, truncated or extra compressed data,
invalid range coding, over/under-production and invalid canonical tags
are errors. End marker or exactly finished markerless stream is allowed
only with exact input consumption and output production.

## Compatibility boundary

SWF 13 is admitted for the existing verified ABC/tag subset. AUTO native
API admission now selects FP11.0 with [the first Socket progress APIs](AVM2_OUTPUT_PROGRESS.md);
this is not full FP11.0 compatibility. [Linker export](../../linker/swl_encode_zws.md)
now converts an authored FWS13 to ZWS13 without promoting its version. Stage3D, later
bytecode/library APIs and platform coverage remain separate work. The previous FWS/CWS paths are unchanged
apart from the additional admitted container version.

Since v0.2754 the same decoder admits the [bounded SWF14–17 subset](SWF17_SUBSET.md) without relaxing validation; the linker preserves those versions too.

## Independent no-end-marker fixture

The [test encoder](../tests/fixtures/avm2/swf13/markerless_encoder.c) uses
liblzma 5.4 or newer with its extended raw LZMA1 filter, a known output length
and no end marker allowed. It decodes its own result with exact consumption and
compares that result to the original SWF body before the VM receives it.
Two independent sets of properties are exercised; the VM must reject the
count-correct streams with an extra byte or a truncated final byte and retain
the prior root. This is a test-only oracle, not the FlashVM decoder or a new
runtime dependency. Enable it as shown in the [tutorial](../examples/actionscript/swf13_zws/README.md).
The default corpus still runs without liblzma development headers.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../include/flashvm/flashvm.h#L90) |
| `fvm_swf_info` | function | [include/flashvm/swf.h:53](../include/flashvm/swf.h#L53) |
| `fvm_swf_inspect` | function | [include/flashvm/swf.h:49](../include/flashvm/swf.h#L49) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `fvm_swf_stage_bounds` | function | [include/flashvm/swf.h:45](../include/flashvm/swf.h#L45) |
<!-- source-links:end -->
