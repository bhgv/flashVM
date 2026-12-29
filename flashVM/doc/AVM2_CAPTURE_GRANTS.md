# AVM2 capture consent by source URL

[Русский](AVM2_CAPTURE_GRANTS.ru.md) · [R37](SWF36_SUBSET.md) · [Policy](../src/standard/capture_origin.cpp)

The embedding host owns the device, validates the final movie URL and obtains
user consent separately for the camera and microphone. Set native provenance
with [`fvm_movieclip_set_source`](../include/flashvm/movieclip.h#L239) before executing the movie. Keep the initialized
AVM2 root alive for the grant. Use this C89 fragment between script turns,
on the owner thread, outside callbacks, GC and teardown.

- [fvm_avm2_set_camera_source_for_movie](../include/flashvm/avm1_camera.h#L50) replaces the camera and limits Camera.names and getCamera. Revocation clears attached video surfaces.
- [fvm_avm2_set_microphone_source_for_movie](../include/flashvm/avm1_microphone.h#L43) replaces the microphone and limits Microphone.names, getMicrophone and the enhanced acquisition path. Replacement stops the old monitor.

### Integration fragment

```c
#include "flashvm/avm1_camera.h"
#include "flashvm/avm1_microphone.h"

FVM_Result grant_selected(FVM_Context *context, FVM_Object *movie,
    const char *label, int audio)
{
    if (audio)
    {
        return fvm_avm2_set_microphone_source_for_movie(context, movie, label);
    }
    return fvm_avm2_set_camera_source_for_movie(context, movie, label);
}

FVM_Result revoke_selected(FVM_Context *context, int audio)
{
    if (audio)
    {
        return fvm_avm1_set_microphone_source(context, 0);
    }
    return fvm_avm1_set_camera_source(context, 0);
}
```

### Contract

Both calls take owner `context`, retained root `movie` and nonempty UTF-8
`name` with the respective existing device label limit. They copy the label
and explicit URL, without retaining the root. The URL must be HTTP(S), at
most 4096 bytes, with no control bytes, spaces, backslashes or @ signs.
There is no automatic URL normalization or fallback to a library base.
Granting one device leaves the other unchanged.

The VM checks the exact source bytes of the current ABC activation.
A different scheme, port, path, query or fragment yields an empty device
list and null acquisition. A missing caller also fails closed. All loaded
documents with the same exact URL share the grant. The API controls discovery
and acquisition only. It cannot retract copies of previously delivered data
or control a reference explicitly shared by an authorized script. Revoke
before navigation, unload or changing provenance. Keep mutually untrusted
content in separate contexts. Calling the old source setters with non-null
labels deliberately exposes the device to the entire context.

Both functions return [`FVM_OK`](../include/flashvm/flashvm.h#L44) after publication, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47)
for wrong phase, root, label or prohibited URL bytes, [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) for
a missing source or device prototype, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) for a non-HTTP(S)
or overlong source and [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) on allocation failure.
Preparation failure preserves the old grant. Cleanup and status handlers
for the old device run after replacement and may propagate an error with
the new source already installed. No system permission dialog is opened.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../include/flashvm/avm1_camera.h#L34) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_set_source` | function | [include/flashvm/movieclip.h:239](../include/flashvm/movieclip.h#L239) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
