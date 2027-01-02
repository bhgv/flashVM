# fvm_fre_context_object

**0.3112 · ExtensionContext.call.** On an AS3-created instance, an unknown function name or a malformed key, including an embedded zero, raises ArgumentError. A call after dispose raises Error, as does an invalid native result token. These exceptions have errorID 0. The private marker belongs to the function, so a saved reference follows the same rule after collection and even when invoked with a different receiver. No pointer to a disposed context is retained. The [AVM2 adapter](../src/avm2/native_lease_call.cpp) passes through allocation errors, unsupported data and execution limits. Host-created proxies and calls through [fvm_function_invoke](../include/flashvm/function.h#L79) retain the C contract. [Regression](../tests/fre_air.cpp) covers SWF 44, 50 and 51 in both modes.

**0.3107 · StatusEvent.** Each successful unpaused [fvm_advance](FVM_ADVANCE.md) with an active AIR root, even with zero elapsed time, delivers at most one queued status to an AS3-created ExtensionContext after normal playback work. The [dispatcher](../src/capi/fre_dispatch.cpp) rotates extensions and instances before entering a listener. Each instance retains FIFO order. No listener runs under the registry lock. The listener may call dispose, which drops all remaining messages on that instance. Listener errors propagate with the event consumed. Explicitly created host contexts still use [manual dispatch](FVM_FRE_CONTEXT_DISPATCH_STATUS.md). A direct movie clip step does not poll. [Regression](../tests/fre_air.cpp) covers pause, reentry, exceptions, self-disposal and three simultaneous queues.

The [AIR factory](FVM_FRE_EXTENSION_PUBLISH.md) limits one registration to a copied ID of 1 through 1024 bytes and a positive host-selected count of live AS3 instances. At capacity creation returns null without entering the initializer. [Tests](../tests/fre_air.cpp) exercise rejection, release and slot reuse.

**0.3104 · Shared data.** On a [host-issued object](FVM_FRE_CONTEXT_OBJECT.md) use `ctx.actionScriptData = value` or `ctx["actionScriptData"]`. The [native getter](FREGETCONTEXTACTIONSCRIPTDATA.md) and [setter](FRESETCONTEXTACTIONSCRIPTDATA.md) see the same slot. It starts as null and stays separate from native data and other contexts. Assignment accepts null, Boolean, Number, valid counted UTF-8 strings and supported local FRE objects. The adapter pins objects by identity, copies strings including embedded zero bytes and validates the replacement before releasing the old value. An unsupported value or exhausted FRE budget leaves the slot unchanged. Retained guest references lose access on disposal.

~~~as3
function share(ctx:*):void {
    ctx.actionScriptData = {phase:"ready"};
    ctx.call("start", 42);
    trace(ctx["actionScriptData"]);
}
~~~

The example assumes the host registered start. This is the [AIR property](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionContext.html) on the explicitly supplied FlashVM proxy. The host still controls discovery and disposal.

[Русский](FVM_FRE_CONTEXT_OBJECT.ru.md) · [FRE](FRE_ADAPTER.md) · [fre.h](../include/flashvm/fre.h) · [fre_proxy.inc](../src/capi/fre_proxy.inc)

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_context_object(FVM_FREContext *context, FVM_Object **out);
~~~

Pass the object to AS3 as a dynamically typed value. Both context.call("change", 2) and context["call"]("change", 2) use [one Function](FVM_FRE_CONTEXT_DISPATCHER.md). The call member uses a private revocable lease. Ordinary EventDispatchers gain no method. Register a status listener with addEventListener. Deliver one queued message with [fvm_fre_context_dispatch_status](FVM_FRE_CONTEXT_DISPATCH_STATUS.md) on this same object. The listener observes it as target and currentTarget. This host-created object uses manual polling.

Link a C89 host with flashvm. Pass a live context and separate output out on the owner thread outside collection and callback execution. [FVM_OK](../include/flashvm/flashvm.h#L44) returns the same borrowed object each time. Different contexts have independent objects. A pin keeps the object alive through [context disposal](FVM_FRE_CONTEXT_DISPOSE.md). Calls retained by the guest return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) after revocation. The host manages creation and disposal. Only give this object to guests authorized for the whole table.

Failure preserves out. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) indicates a missing pointer or busy or detached context. Allocation failure returns [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Lease creation and pin errors propagate. Tests cover [calls](../tests/fre_context.cpp) and [events](../tests/fre_status_avm2.cpp) on SWF 9 and AIR SWF 51 in both interpreter and JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:219](../include/flashvm/fre.h#L219) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:237](../include/flashvm/fre.h#L237) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:61](../src/capi/fre_context_private.hpp#L61) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
