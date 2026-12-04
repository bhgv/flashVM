# Grant one RTMP application to a disk-root SWF

[Русский](FVM_AVM1_ENABLE_RTMP_ENDPOINT.ru.md) · [RTMP playback](AVM1_NET_STREAM.md)

```c
#include <flashvm/avm1_data.h>

FVM_Result fvm_avm1_enable_rtmp_endpoint(FVM_Context *context, FVM_Object *root, const char *endpoint);
```

Register a [persistent transport](FVM_AVM1_SET_RTMP_TRANSPORT.md) or an
extended data provider with [`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L78).
Call from the context owner. Pass a valid `root` MovieClip from `context` and
an application address in the exact form `rtmp://host:port/app`. With a
persistent transport, the host may also be a bracketed IPv6 literal and the
scheme may be `rtmps`. ASCII DNS names and IPv4 addresses work with either
provider. The port is explicit and lies between 1024 and 65535. App and
stream names each use at most 127 ASCII letters, digits, dots, underscores
or hyphens.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) pins the root, copies the endpoint and replaces the preceding grant.
Malformed endpoints, missing arguments and a foreign root return
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). The result can also report [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46).
On failure the previous grant is retained. The VM applies the original disk
source and UseNetwork checks before requests are sent. The host owns the
transport and its authorization for that address.

For example, the Linux desktop flag `--rtmp-endpoint rtmp://media.example:1935/live`
configures this grant before running the root. The movie connects to that
address and calls `NetStream.play("demo")`. Revocation and provider changes
follow the [loopback grant lifecycle](FVM_AVM1_ENABLE_LOCAL_RTMP.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_enable_rtmp_endpoint` | function | [include/flashvm/avm1_data.h:96](../include/flashvm/avm1_data.h#L96) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:78](../include/flashvm/avm1_data.h#L78) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:217](../src/core/runtime.hpp#L217) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
