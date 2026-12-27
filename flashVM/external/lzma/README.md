# LZMA1 decoder and linker encoder (7-Zip SDK 26.06)

[Русский](README.ru.md) · [Provenance](PROVENANCE.json) · [SWF container](../../doc/SWF13_ZWS.md)

Thirteen unchanged public-domain Igor Pavlov source files from ip7z/7zip commit
`d3296e39e1f1f92c7b41c0c3848e65640428d42d` (tag 26.06). Individual Git blobs
and SHA-256 values were checked and recorded; no whole upstream archive was
fetched. The original source notices are preserved. No archive reader, generated binary, system liblzma or network fetch is required.
The VM still builds only the five original decoder files; the standalone
[SWL encoder](../../../linker/swl_encode_zws.md) uses the eight extra source files
with `Z7_ST` and its own bounded allocator.

CMake 3.10 compiles the decoder and its private adapter as C99 objects into
the existing static FlashVM archive. The VM-facing declaration is C90;
the VM itself stays C++98/C90. The adapter uses `LzmaDecode` (not the
streaming dictionary allocator), so the output buffer serves as the
dictionary and the separately budgeted probability table is the only SDK
heap allocation. A large advertised dictionary does not allocate memory.
