# fvm_swf_set_library_stream_reader

[Русский](FVM_SWF_SET_LIBRARY_STREAM_READER.ru.md) · [Load SWF and images from AS3](AVM2_SWF_LOADER.md)

Install a provider for AVM2 `Loader.load` sources with a known encoded size.
It participates in the existing Loader queue and serves one chunk per
eligible owner tick. Use `<flashvm/swf.h>` and link `flashvm`.

```c
FVM_Result fvm_swf_set_library_stream_reader(FVM_Context *context,
    FVM_SWFLibraryOpenStream reader, void *userdata);
```

| Parameter | Contract |
| --- | --- |
| `context` | The context that owns playback and performs the calls. |
| `reader` | Callback for future opens. Pass `NULL` to remove it. |
| `userdata` | Borrowed argument for `reader`. Keep it alive until replacement or context destruction. Existing streams keep their own `state`. |

The function returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) on installation or removal. It returns
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) if the context is null, disposing, importing or in
a guarded native callback or collection. Set the provider from the context
owner between VM operations. The initial setting is `NULL`.

## Provider callbacks

`reader(base, reference, out, userdata)` receives borrowed NUL-terminated
paths and a zeroed descriptor. `base` is the originating movie's location or
the default set by [`fvm_swf_set_library_reader`](../include/flashvm/swf.h#L80). `reference` is a relative or
absolute VFS path. On success, fill `out->location` with a canonical nonempty
path of up to 4,096 bytes and `out->size` with the exact nonzero encoded size.
Fill `out->read`, and put any provider state and optional cleanup in
`out->state` and `out->release`. Keep `location` available through cleanup.

`read(state, offset, bytes, capacity, used)` writes no more than `capacity`
bytes into the VM's buffer at the supplied offset. Offsets and capacities
count encoded bytes. Capacity is the space left in the destination buffer.
The provider applies its own source limits, including the per-fid Styx I/O
unit for a mounted file. Set `*used` to a positive count on [`FVM_OK`](../include/flashvm/flashvm.h#L44). A short
positive read is valid. Zero or a count beyond capacity fails the request.
The buffer is borrowed through the call. The VM calls `release(state)` once
for a descriptor with a release callback, including on an unsuccessful open.
Callbacks execute on the VM owner and may wait for a synchronous VFS reply.

Return [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) from the opener to delegate an individual request
to the complete-buffer provider. Other provider failures report `IO_ERROR`.
The VM propagates its out-of-memory and pending exception results. The
context's configured memory limit bounds the combined pending encoded and
inflated SWF buffers. The Loader decodes a streamed CWS as chunks arrive and
reports progress in encoded bytes.
This entry point applies to VFS `Loader.load`. `Loader.loadBytes` uses its
memory snapshot, and `URLLoader` and SWF library imports use their buffered
providers. It is available on all FlashVM ports with AVM2 Loader support.

## Example

The [memory provider example](../tests/avm2_loader_stream.cpp) registers an
opener, checks that offsets advance, stops the first request from
`PROGRESS` and deliberately ends another after the first chunk. A final
request completes and releases the lease. The [Styx provider](../src/styxrpc/movie_load.c)
uses a stable VFS fid for the same contract.

[Public header](../include/flashvm/swf.h) · [Registration](../src/swf/import_assets.cpp) · [Stream lifetime](../src/avm2/loader_stream.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:368](../src/core/runtime.hpp#L368) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_swf_set_library_reader` | function | [include/flashvm/swf.h:80](../include/flashvm/swf.h#L80) |
| `fvm_swf_set_library_stream_reader` | function | [include/flashvm/swf.h:120](../include/flashvm/swf.h#L120) |
| `FVM_SWFLibraryOpenStream` | callback typedef | [include/flashvm/swf.h:110](../include/flashvm/swf.h#L110) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
