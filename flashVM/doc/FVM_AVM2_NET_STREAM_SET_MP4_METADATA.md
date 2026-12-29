# fvm_avm2_net_stream_set_mp4_metadata

[Русский](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.ru.md) · [R36](SWF35_SUBSET.md) · [C89 declaration](../include/flashvm/avm2_net_stream.h) · [Reader](../src/standard/connection/mp4_metadata.cpp)

A remuxing host can supply one complete MP4 `moov` for the same source
it delivers as progressive FLV. Call on the owner thread of `context`,
outside GC and teardown, with a retained `stream` and the nonzero `serial`
from its accepted request. Wait for `play` to return, then call before
the first body byte. The host owns `bytes` for this call and counts the
whole box in `size`, including its 8 or 16 byte header. The function
copies the selected fields synchronously. A successful replacement
supersedes the previous header. No script runs during submission.

### C89 integration fragment

This helper lets a host proceed with ordinary FLV when the profile or
format is unsupported. The host still sends the remaining chunks and
completion for the same ticket.

```c
#include "flashvm/avm2_net_stream.h"
#include "flashvm/avm1_data.h"

FVM_Result submit_first_chunk(FVM_Context *context, FVM_Object *stream,
    unsigned long serial, const void *moov, size_t length, const void *flv, size_t count)
{
    FVM_Result status = fvm_avm2_net_stream_set_mp4_metadata(context, stream, serial, moov, length);
    if (status != FVM_OK && status != FVM_UNSUPPORTED)
    {
        return status;
    }
    return fvm_avm1_data_update(context, stream, serial, FVM_AVM1_DATA_CHUNK, flv, count);
}
```

### Results and lifetime

- [`FVM_OK`](../include/flashvm/flashvm.h#L44) commits the copied fields until close or source replacement.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) covers an invalid owner, absent input, invalid GC state, malformed box sizes, duplicate headers or invalid UTF-8 in a selected string.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) means an expired or mismatched ticket, RTMP or late submission.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) covers pre-FP20 callers, no usable fields, ambiguous video selection, unsupported matrix version or exceeded limits.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) reports allocation failure. Every failure preserves the previous header.

The input limit is 1 MiB and the visit limit is 4096, including a second
pass over the selected track. Exactly one `mdia.hdlr` with `vide` is required
among the tracks. Boxes require explicit lengths. From effective FP24 up to
16 v1 UUID strings on that track are delivered as `info.sphericalVideoInfo`
in source order, without NUL, XML validation or external lookups.

[FP20](https://community.adobe.com/questions-638/12-28-2015-release-flash-player-20-709581)
and later expose available `movieHeaderBoxMatrix` and `trackHeaderBoxMatrix`.
FlashVM provisionally represents each as a nine-number Array in file order.
Indices 2, 5 and 8 use signed 2.30, others signed 16.16. Exact unit quarter
turns compose modulo 360 for StageVideo AUTO and override the FLV rotation.
Translation is ignored. Other transforms preserve the FLV angle. A manual
plane override still wins. The player retains ordinary AMF fields, overwrites
same-name fields supplied by the adapter, and can report headers without an
FLV metadata tag. Read the fields in `client.onMetaData(info)`. Rewinding to
zero repeats the callback. See the [progressive test](../tests/stage_video_mp4.hpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `fvm_avm2_net_stream_set_mp4_metadata` | function | [include/flashvm/avm2_net_stream.h:44](../include/flashvm/avm2_net_stream.h#L44) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
