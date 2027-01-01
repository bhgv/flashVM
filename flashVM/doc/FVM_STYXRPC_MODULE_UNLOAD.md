# fvm_styxrpc_module_unload

**0.3101 · Live exports.** When [function transfer](REMOTE_FUNCTIONS.md) is enabled, a broker can retain several native Functions with the same global name or several private methods from independent loads. A successful single or batch revocation, extension disposal or [DisVM module unload](FVM_STYXRPC_MODULE_UNLOAD.md) now drops the corresponding broker pins in one pass. A rejected batch leaves the targets live. A stale local Function can still be rooted by the caller, but invoking or exporting it again returns [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Explicitly retiring only the broker target of a live Function still allows a fresh export. Reclaim the heap before unloading a module and keep its session alive until the call has returned.

[Русский](FVM_STYXRPC_MODULE_UNLOAD.ru.md) · [Private Functions from local and DisVM modules](AIR_RUNTIME.md#native-private)

```c
#include "flashvm/styxrpc_module.h"
#include "flashvm/function.h"

FVM_Result fvm_styxrpc_module_unload(FVM_Context *context, FVM_Object *proxy);
```

Link with flashvm_styxrpc (FVM_ENABLE_STYXRPC=ON). Use only on the context owner thread, outside collection and teardown. No flags or default arguments.

Retire the given typed proxy on its owning context. Keep it rooted across any
later use. This is the host entry for the same operation as os.unload. It
revokes every outstanding method token for this exact proxy before releasing
the directory. Other proxies of the same path and independently retained result
channels keep their own lifetimes. No implicit reload, retry or session shutdown.

[FVM_OK](../include/flashvm/flashvm.h#L44) retires the proxy. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means already closed (the script wrapper
returns false). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects a foreign or invalid object,
unavailable owner or active leased call, with all bindings intact. Retry after
the handler has returned. An ordinary proxy call already in flight defers
directory release until return. Cleanup may wait for a Styx clunk. A stopped
worker uses deferred cleanup. The status reports local retirement only.
Keep the session alive until the last outstanding user has finished.

## Example

For a rooted proxy in ctx this cleanup treats a second close as success and propagates a busy error.

```c
FVM_Result status = fvm_styxrpc_module_unload(ctx, proxy);
if (status == FVM_NOT_FOUND)
{
    return FVM_OK;
}
return status;
```

[Implementation](../src/styxrpc/module_import.c) · [Runnable test](../tests/styxrpc/module-lease.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_module_unload` | function | [include/flashvm/styxrpc_module.h:100](../include/flashvm/styxrpc_module.h#L100) |
<!-- source-links:end -->
