# fvm_avm1_set_data_request

[Русский](FVM_AVM1_SET_DATA_REQUEST.ru.md) · [Data loads](AVM1_XML_DATA.md) · [Delivery](FVM_AVM1_DATA_UPDATE.md)

Register the host sink for GET requests from `XML.load()`,
`LoadVars.load()` and `LoadVars.sendAndLoad(..., "GET")`. Include
`flashvm/avm1_data.h` and link FlashVM.

```c
FVM_Result fvm_avm1_set_data_request(FVM_Context *context,
                                    FVM_AVM1DataRequest request,
                                    void *userdata);
```

`context` is the live owner context. `request` is invoked synchronously
on its owner thread to accept a request into a queue. It receives the context,
the destination object, the URL bytes and byte count, a nonzero request
serial, and `userdata`. Return [`FVM_OK`](../include/flashvm/flashvm.h#L44) after queueing. Other results
reject the request. The ActionScript call returns false on a declined
request, and propagates allocation failure as a VM error.

Copy the counted URL and pin the destination with `fvm_gc_pin()` to retain
them after the callback. Keep I/O off the callback. When the transfer is
ready, pass the pinned destination and serial to `fvm_avm1_data_update()`
from the owner thread. Release the pin when the request ends or the host
drops it.

The context borrows `userdata` until replacement or destruction. A null
request with null userdata disables new loads. The function returns
[`FVM_OK`](../include/flashvm/flashvm.h#L44) on registration and [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for an invalid
context state or nonnull userdata with a null callback. Registration does
not start a transfer or cancel previous requests. To accept POST as well,
use the [extended callback](FVM_AVM1_SET_DATA_REQUEST_EX.md).

[Declaration](../include/flashvm/avm1_data.h) · [Desktop binding](../frontend/common/player_impl/navigation_requests.inc) · [Usage test](../tests/standard_xml_data.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:123](../include/flashvm/avm1_data.h#L123) |
| `fvm_avm1_set_data_request` | function | [include/flashvm/avm1_data.h:71](../include/flashvm/avm1_data.h#L71) |
| `FVM_AVM1DataRequest` | callback typedef | [include/flashvm/avm1_data.h:56](../include/flashvm/avm1_data.h#L56) |
| `FVM_Context` | struct | [src/core/runtime.hpp:345](../src/core/runtime.hpp#L345) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
