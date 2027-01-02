# fvm_fre_extension_status_notify

[Русский](FVM_FRE_EXTENSION_STATUS_NOTIFY.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Pending count](FVM_FRE_EXTENSION_STATUS_PENDING.md)

Install a native wake for every manual or AS3-created context of one live
FRE extension. This allows an embedding application to wake an event-driven
owner when a worker posts status, rather than poll for new messages.

```c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_status_notify(FVM_FREExtension *extension,
    void (*wake)(void *), void *state);
```

Link with flashvm. Call only on the idle owning VM thread outside collection
and native callbacks. `extension` is an open, attached extension returned
by the host registration API. `wake` is a borrowed callback; `state` is the
borrowed argument, which may be NULL. Pass NULL for both to clear it.
Replacing or clearing the pair synchronizes with all previous invocations.

[FVM_OK](../include/flashvm/flashvm.h#L44) means the pair was installed. If messages are already queued, a new
non-null wake is called once before return. Each later successful
[FREDispatchStatusEventAsync](FREDISPATCHSTATUSEVENTASYNC.md) calls the
registered wake once. Invalid arguments, a detached or busy extension, or a
non-null state with a null wake return [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) and retain the
previous registration. No new queue or event payload is allocated here.

The callback runs on the posting thread (or the registering owner for
existing messages) under the status registry mutex. It must only signal a
native wait mechanism nonblockingly, must not enter FlashVM or FRE, acquire
a lock that can depend on FRE, or throw. An unexpected C++ exception in the
wake is contained; the event stays queued. Clearing or extension/VM
detachment revokes the callback before its state may be destroyed.

Wake delivery is not script execution and is not one-to-one with drained
records. On the owner, use [fvm_fre_extension_status_pending](FVM_FRE_EXTENSION_STATUS_PENDING.md)
after handling available events. For manual contexts, call
[fvm_fre_context_poll_status](FVM_FRE_CONTEXT_POLL_STATUS.md) or
[fvm_fre_context_dispatch_status](FVM_FRE_CONTEXT_DISPATCH_STATUS.md).
An active unpaused AIR movie can use [fvm_advance](FVM_ADVANCE.md) with
zero elapsed milliseconds to deliver one guest event per call. Recheck
pending work before sleeping; do not spin while an AIR movie is paused.
The application owns the wait primitive and defines its lost-wake-safe
sleep handshake. This function does not install a default player wake.

[Declaration](../include/flashvm/fre.h) · [Implementation](../src/capi/fre_status.cpp)
· [Native producer regression](../tests/fre_status.cpp) · [AIR regression](../tests/fre_air.cpp)


## Executable regression

From a configured FlashVM build, run:

```sh
cmake --build . --target flashvm_tests_fre_status
./flashvm_tests_fre_status
```

The test installs a native counter as the wake, posts on a second OS thread,
joins it, replaces and clears the registration, checks the queue count and
revokes the token during concurrent posting. The result is a PASS line.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:219](../include/flashvm/fre.h#L219) |
| `fvm_fre_context_poll_status` | function | [include/flashvm/fre.h:210](../include/flashvm/fre.h#L210) |
| `fvm_fre_extension_status_notify` | function | [include/flashvm/fre.h:195](../include/flashvm/fre.h#L195) |
| `fvm_fre_extension_status_pending` | function | [include/flashvm/fre.h:203](../include/flashvm/fre.h#L203) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
