# fvm_fre_extension_publish

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo and ExtensionInfo.load](AIR_EXTENSION_INFO.md) expose registration status, descriptor text and on-demand activation. For translations the first nonempty XML entry in document order wins.

**0.3112 · ExtensionContext.call.** On an AS3-created instance, an unknown function name or a malformed key, including an embedded zero, raises ArgumentError. A call after dispose raises Error, as does an invalid native result token. These exceptions have errorID 0. The private marker belongs to the function, so a saved reference follows the same rule after collection and even when invoked with a different receiver. No pointer to a disposed context is retained. The [AVM2 adapter](../src/avm2/native_lease_call.cpp) passes through allocation errors, unsupported data and execution limits. Host-created proxies and calls through [fvm_function_invoke](../include/flashvm/function.h#L79) retain the C contract. [Regression](../tests/fre_air.cpp) covers SWF 44, 50 and 51 in both modes.

**0.3111 · AIR 50/51.** For activation via `ExtensionContext.loadExtension(id, null)` the host can register a [verified ANE](FVM_FRE_EXTENSION_DEFER_ANE.md) or [FRE callbacks](FVM_FRE_EXTENSION_DEFER.md) ahead of time. Before activation createExtensionContext returns null and [fvm_fre_context_create](../include/flashvm/fre.h#L101) returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

**0.3107 · StatusEvent.** Each successful unpaused [fvm_advance](FVM_ADVANCE.md) with an active AIR root, even with zero elapsed time, delivers at most one queued status to an AS3-created ExtensionContext after normal playback work. The [dispatcher](../src/capi/fre_dispatch.cpp) rotates extensions and instances before entering a listener. Each instance retains FIFO order. No listener runs under the registry lock. The listener may call dispose, which drops all remaining messages on that instance. Listener errors propagate with the event consumed. Explicitly created host contexts still use [manual dispatch](FVM_FRE_CONTEXT_DISPATCH_STATUS.md). A direct movie clip step does not poll. [Regression](../tests/fre_air.cpp) covers pause, reentry, exceptions, self-disposal and three simultaneous queues.

[Русский](FVM_FRE_EXTENSION_PUBLISH.ru.md) · [FRE](FRE_ADAPTER.md) · [Header](../include/flashvm/fre.h) · [Source](../src/capi/fre_factory.inc)

An AIR movie can choose a context type only after the owner has published a trusted factory. First [open the extension](FVM_FRE_EXTENSION_OPEN.md) or [verify its ANE pair](FVM_FRE_EXTENSION_OPEN_ANE.md). Pass the ID agreed with your extension, using the descriptor ID for ANE. The registration is shared by AIR code in this VM, including loaded AIR domains. Keep untrusted movies in a separate VM.

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_publish(FVM_FREExtension *extension,
    const char *identity, size_t guest_limit);
~~~

Link with flashvm. Call synchronously on the idle owner thread outside GC and callbacks. The live extension stays with the host. The function copies a case-sensitive NUL-terminated identity. Use one or more nonempty segments of ASCII letters, digits, hyphens and underscores separated by dots. The complete ID takes at most [FVM_FRE_NAME_LIMIT](../include/flashvm/fre.h#L15) bytes excluding NUL. The positive guest_limit counts simultaneous AS3 instances of this extension. Manually created host contexts have separate ownership. No archive is executed, no file is accessed and no global symbol is installed.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes once. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers missing or detached handles, busy state, malformed or duplicate IDs, a repeated publication and a zero limit. Failed publication leaves the registry unchanged. [Close](FVM_FRE_EXTENSION_CLOSE.md) removes the registration and finalizes outstanding guests, including after VM destruction. First dispose host-created contexts. No native finalizer runs from collection.

## From ActionScript

For a host call of `fvm_fre_extension_publish(extension, "org.demo", 1)` with the [test callbacks](../tests/fre_air.cpp), the following fragment returns 42 from the native read callback.

~~~as3
import flash.external.ExtensionContext;
var ctx:ExtensionContext = ExtensionContext.createExtensionContext("org.demo", "demo");
if (ctx != null) {
    ctx.actionScriptData = 42;
    trace(ctx.call("read"));
    ctx.dispose();
}
~~~

The factory accepts a UTF-8 type without internal NUL up to [FVM_FRE_NAME_LIMIT](../include/flashvm/fre.h#L15) bytes. Empty and null remain distinct. Unknown IDs, exhausted quotas and rejected initializers return null. Invalid IDs and types raise ArgumentError. Allocation failures propagate. Calling dispose again is harmless. It drops pending status messages and revokes saved callbacks. Release instances explicitly to return capacity. Guests stay pinned until disposal or host close. The [AIR API](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionContext.html) is partially covered. Dynamic package loading, directory access and full SDK error mapping remain open. The CTest flashvm_tests_fre_air exercises SWF 44, 50 and 51 in the interpreter and JIT, including an extracted dispose method and cleanup after detach.

Register before yielding to the player. The listener below closes the context after the first successful result. Native producers must stop using a retired token.

~~~as3
ctx.addEventListener("status", function(event:Object):void {
    trace(event.code, event.level);
    if (event.code == "job.done") {
        ctx.dispose();
    }
});
~~~

Example with the read export from the fixture. The second catch handles a saved reference after disposal.

~~~as3
var saved:Function = ctx.call;
try {
    ctx.call("missing");
} catch (badName:ArgumentError) {
    trace(badName.message);
}
ctx.dispose();
try {
    saved("read");
} catch (closed:Error) {
    trace(closed.message);
}
~~~

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_publish` | function | [include/flashvm/fre.h:161](../include/flashvm/fre.h#L161) |
| `FVM_FRE_NAME_LIMIT` | macro / define | [include/flashvm/fre.h:15](../include/flashvm/fre.h#L15) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
