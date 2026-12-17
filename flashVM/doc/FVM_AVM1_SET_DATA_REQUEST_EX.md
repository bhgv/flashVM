# fvm_avm1_set_data_request_ex

[Русский](FVM_AVM1_SET_DATA_REQUEST_EX.ru.md) · [Data objects](AVM1_XML_DATA.md) · [Event delivery](FVM_AVM1_DATA_UPDATE.md)

Register a host queue for XML and LoadVars GET and POST requests. Include
`flashvm/avm1_data.h` and link FlashVM.

```c
FVM_Result fvm_avm1_set_data_request_ex(FVM_Context *context,
                                        FVM_AVM1DataRequestEx request,
                                        void *userdata);
```

`context` is the live owner context. The VM calls `request` on that
thread during the ActionScript method. The callback receives the context,
the destination object, a borrowed [`FVM_AVM1DataRequestInfo`](../include/flashvm/avm1_data.h#L42), the nonzero
request serial and `userdata`.

| Request field | Value |
| --- | --- |
| `struct_size` | Native size of this structure version. |
| `url`, `url_size` | URL pointer and exact byte count. Resolve relative URLs against the caller's movie. |
| `method` | [`FVM_AVM1_DATA_GET`](../include/flashvm/avm1_data.h#L20) or [`FVM_AVM1_DATA_POST`](../include/flashvm/avm1_data.h#L21). |
| `body`, `body_size` | POST bytes and exact count. GET has a null body and count zero. |
| `headers`, `header_count` | An array of validated [`FVM_AVM1DataHeader`](../include/flashvm/avm1_data.h#L33) pairs with terminated names and values. GET has a null array and count zero. POST includes Content-Type. |
| `flags` | Optional capabilities. If `struct_size` covers this field and [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L22) is set, the host may also send [`FVM_AVM1_DATA_CHUNK`](../include/flashvm/avm1_data.h#L17). |

The [`FVM_AVM1_DATA_MEDIA_POLICY`](../include/flashvm/avm1_data.h#L24) flag asks the host to check access to
progressive video pixels. Preserve the requesting movie's origin through
redirects. Report a verified grant for that origin with
[`FVM_AVM1_DATA_MEDIA_POLICY_URL`](../include/flashvm/avm1_data.h#L19). This replaces the ordinary final URL
notification for the same serial.
[Delivery contract](FVM_AVM1_DATA_UPDATE.md)

Return [`FVM_OK`](../include/flashvm/flashvm.h#L44) after accepting the request. An ActionScript call returns
false when the queue declines it. Allocation failure propagates as a VM
error. If the queue retains a request, copy the URL, body and all header
strings and pin the destination with `fvm_gc_pin()`. Run transport work
outside the callback. Use the serial to report progress and terminal events
through `fvm_avm1_data_update()` on the owner thread. For an HTTP response,
deliver [`FVM_AVM1_DATA_HTTP_STATUS`](../include/flashvm/avm1_data.h#L16) before the body event.

The context borrows `userdata` until the next registration or its
destruction. This registration replaces the GET-only sink. A null callback
and null userdata disable new requests. The host manages the lifetime and
cancellation of requests it already accepted. Return values for registration
are [`FVM_OK`](../include/flashvm/flashvm.h#L44) or [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid context state or nonnull
userdata without a callback.

The desktop example copies the request in its queue callback, runs the
worker with native bytes, reports events on the owner and releases the pin.
[Header](../include/flashvm/avm1_data.h) · [Queue](../frontend/common/player_impl/navigation_requests.inc) · [Delivery](../frontend/common/player_impl/resource_service.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `FVM_AVM1_DATA_GET` | macro / define | [include/flashvm/avm1_data.h:20](../include/flashvm/avm1_data.h#L20) |
| `FVM_AVM1_DATA_HTTP_STATUS` | macro / define | [include/flashvm/avm1_data.h:16](../include/flashvm/avm1_data.h#L16) |
| `FVM_AVM1_DATA_MEDIA_POLICY` | macro / define | [include/flashvm/avm1_data.h:24](../include/flashvm/avm1_data.h#L24) |
| `FVM_AVM1_DATA_MEDIA_POLICY_URL` | macro / define | [include/flashvm/avm1_data.h:19](../include/flashvm/avm1_data.h#L19) |
| `FVM_AVM1_DATA_POST` | macro / define | [include/flashvm/avm1_data.h:21](../include/flashvm/avm1_data.h#L21) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:22](../include/flashvm/avm1_data.h#L22) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:81](../include/flashvm/avm1_data.h#L81) |
| `FVM_AVM1DataHeader` | struct | [include/flashvm/avm1_data.h:33](../include/flashvm/avm1_data.h#L33) |
| `FVM_AVM1DataRequestEx` | callback typedef | [include/flashvm/avm1_data.h:66](../include/flashvm/avm1_data.h#L66) |
| `FVM_AVM1DataRequestInfo` | struct | [include/flashvm/avm1_data.h:42](../include/flashvm/avm1_data.h#L42) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
