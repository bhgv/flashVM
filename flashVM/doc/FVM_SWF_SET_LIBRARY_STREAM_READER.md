# fvm_swf_set_library_stream_reader

[Русский](FVM_SWF_SET_LIBRARY_STREAM_READER.ru.md) · [Load SWF and images from AS3](AVM2_SWF_LOADER.md)

Install a provider for AVM2 `Loader.load`, `URLLoader.load` and `URLStream.load`.
The Loader queue publishes up to one confirmed chunk per request per owner tick. Use `<flashvm/swf.h>` and link `flashvm`.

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
path of up to 4,096 bytes and `out->size` with the exact encoded size. A source may be empty for URLLoader or URLStream.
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

For an asynchronous provider, set the trailing `poll_size` callback. You can
leave `out->size` at zero and return [`FVM_OK`](../include/flashvm/flashvm.h#L44) from the opener after admitting
the request. The VM calls `poll_size(state, &size)` until it reports the exact
encoded size. An empty result completes without calling `read`. `poll_size` and `read` may return [`FVM_SWF_STREAM_PENDING`](../include/flashvm/swf.h#L84)
while work is in flight. They leave the output parameters unchanged in that
case. The VM retries on another owner tick and publishes no progress until
`read` confirms bytes. Pending callbacks may keep their own native state.
The supplied buffers and output parameter addresses are borrowed only during
each call. The provider should cancel and clean up its native operation when
`release(state)` runs.

Return [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) from the opener to delegate an individual request
to the complete-buffer provider. Other provider failures report `IO_ERROR`.
The VM propagates its out-of-memory and pending exception results. The
context's configured memory limit bounds the combined pending encoded and
inflated SWF buffers. The Loader decodes a streamed CWS as chunks arrive and
reports progress in encoded bytes.
`URLStream` exposes only the confirmed prefix. `URLLoader` publishes text,
binary data or decoded variables at completion. `Loader.loadBytes` uses its
memory snapshot. SWF library imports use their complete-buffer provider.
The callback API is available on all FlashVM ports with AVM2 Loader support.

## Example

The [memory provider example](../tests/avm2_loader_stream.cpp) registers an
opener, checks that offsets advance, stops the first request from
`PROGRESS` and deliberately ends another after the first chunk. A final
request completes and releases the lease. The [Styx provider](../src/styxrpc/movie_stream.c)
uses a stable VFS fid and asynchronous polling on native multiplexed and sequential mounts.

[Public header](../include/flashvm/swf.h) · [Registration](../src/swf/import_assets.cpp) · [Stream lifetime](../src/avm2/loader_stream.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_swf_set_library_reader` | function | [include/flashvm/swf.h:80](../include/flashvm/swf.h#L80) |
| `fvm_swf_set_library_stream_reader` | function | [include/flashvm/swf.h:136](../include/flashvm/swf.h#L136) |
| `FVM_SWF_STREAM_PENDING` | macro / define | [include/flashvm/swf.h:84](../include/flashvm/swf.h#L84) |
| `FVM_SWFLibraryOpenStream` | callback typedef | [include/flashvm/swf.h:126](../include/flashvm/swf.h#L126) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
