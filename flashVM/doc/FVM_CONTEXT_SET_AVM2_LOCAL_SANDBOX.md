# fvm_context_set_avm2_local_sandbox

[Русский](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.ru.md) · [SWF34](SWF34_SUBSET.md#targets) · [AVM2](AVM2_API_PROFILE.md) · [C90](../examples/embedding/avm2_api_profile/README.md)

```c
#include "flashvm/avm2_api_profile.h"
FVM_Result fvm_context_set_avm2_local_sandbox(FVM_Context *context, FVM_AVM2LocalSandbox mode);
```

Link FlashVM. Select the local AVM2 policy on the owner thread of a
borrowed, idle context before loading any movie or starting work. A call
returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) on success. A null, active, loaded or closing context or
an unknown mode returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) and preserves the selection.
The synchronous setter retains no pointers, allocates nothing, makes no
callbacks and performs no I/O. The setting lasts until context destruction,
including across movie replacement.

| mode | Effect on local AVM2 content |
| --- | --- |
| [`FVM_AVM2_LOCAL_AUTO`](../include/flashvm/avm2_api_profile.h#L60) | Default. Use network mode for a SWF34+ root or caller, or an explicit FP23+ profile. Otherwise preserve earlier provider routing. Lowering the API ceiling does not restore file access to SWF34+. |
| [`FVM_AVM2_LOCAL_FILE`](../include/flashvm/avm2_api_profile.h#L61) | Report localWithFile. Allow mounted reads. Block socket connections, external calls and policy-file dispatch. |
| [`FVM_AVM2_LOCAL_NETWORK`](../include/flashvm/avm2_api_profile.h#L62) | Report localWithNetwork. Block local VFS loads. Network bridges still require their host policies. |
| [`FVM_AVM2_LOCAL_TRUSTED`](../include/flashvm/avm2_api_profile.h#L63) | Report localTrusted. Permit both paths subject to existing providers. Reserve this setting for a context containing only local content you trust. |

Set movie sources before executing code. An HTTP(S) child or root reports
remote under the new policy and gets no local VFS access. An unrecognized
scheme or missing root is treated conservatively. A Worker receives file
restrictions or a network-only setting, without the parent's trust or host
callbacks. Separate contexts are required for different local trust levels.

The mounted Loader.load, URLLoader.load and URLStream.load paths check
before replacing queued content. ByteArray snapshots and unload stay
available. Socket.connect, XMLSocket construction and connect,
ExternalInterface.call/addCallback, Security.loadPolicyFile, nonlocal
NetConnection.connect and FileReference transfers check before provider
dispatch. Sound.load, non-RTMP NetStream.play and sendToURL distinguish
relative paths from explicit HTTP(S) URLs in restricted modes. A denied
request raises SecurityError 2148. This is a FlashVM policy choice.
The policy does not mount files, establish cross-origin grants or validate
redirects for the host. A provider must independently validate the final
target, authorization and response provenance.

```c
FVM_Result restrict_local_movie(FVM_Context *context)
{
    return fvm_context_set_avm2_local_sandbox(context, FVM_AVM2_LOCAL_NETWORK);
}
```

[Security](https://airsdk.dev/reference/actionscript/3.0/flash/system/Security.html) · [avm2_local_sandbox.cpp](../tests/avm2_local_sandbox.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_LOCAL_AUTO` | enum constant | [include/flashvm/avm2_api_profile.h:60](../include/flashvm/avm2_api_profile.h#L60) |
| `FVM_AVM2_LOCAL_FILE` | enum constant | [include/flashvm/avm2_api_profile.h:61](../include/flashvm/avm2_api_profile.h#L61) |
| `FVM_AVM2_LOCAL_NETWORK` | enum constant | [include/flashvm/avm2_api_profile.h:62](../include/flashvm/avm2_api_profile.h#L62) |
| `FVM_AVM2_LOCAL_TRUSTED` | enum constant | [include/flashvm/avm2_api_profile.h:63](../include/flashvm/avm2_api_profile.h#L63) |
| `FVM_AVM2LocalSandbox` | enum | [include/flashvm/avm2_api_profile.h:58](../include/flashvm/avm2_api_profile.h#L58) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:71](../include/flashvm/avm2_api_profile.h#L71) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
