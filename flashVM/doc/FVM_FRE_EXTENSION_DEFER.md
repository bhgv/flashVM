# fvm_fre_extension_defer

[Русский](FVM_FRE_EXTENSION_DEFER.ru.md) · [FRE](FRE_ADAPTER.md) · [fvm_fre_extension_defer_ane](FVM_FRE_EXTENSION_DEFER_ANE.md) · [fre.h](../include/flashvm/fre.h) · [C](../src/capi/fre_open.inc)

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_defer(FVM_Context *owner, const char *identity,
    size_t guest_limit, FREInitializer initializer, FREFinalizer finalizer,
    FVM_FREExtension **out);
~~~

Supply a NUL-terminated identity and a required initializer. Pass 0 for an absent finalizer. The name is copied.

Call on the idle owner thread outside GC and callbacks. [Publication](FVM_FRE_EXTENSION_PUBLISH.md) defines ID syntax, uniqueness within this VM and the positive concurrent AS3 instance quota guest_limit. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) includes zero quota, malformed or duplicate IDs. Allocation may return [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Only [FVM_OK](../include/flashvm/flashvm.h#L44) writes the host handle to out. Do not publish it again. Keep callback code valid through [close](FVM_FRE_EXTENSION_CLOSE.md).

Before activation createExtensionContext returns null and [fvm_fre_context_create](../include/flashvm/fre.h#L101) returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). In AIR 50 and 51 the first loadExtension invokes the initializer. Repeat calls on an active registration return true. An unknown ID or missing factory yields false. A malformed ID or a non-null folder raises ArgumentError. Path loading is unavailable. An incomplete table triggers cleanup once. A C++ exception returns [FVM_ERROR](../include/flashvm/flashvm.h#L45) to the host on the first attempt. Failure is final for this handle. Close and register again to retry. Closing before activation skips both callbacks. The [test](../tests/fre_air_delayed.inc) also covers absence of this method in SWF 44.

~~~as3
import flash.external.ExtensionContext;
if (ExtensionContext.loadExtension("org.demo", null)) {
    var ctx:ExtensionContext = ExtensionContext.createExtensionContext("org.demo", null);
    if (ctx != null) {
        ctx.dispose();
    }
}
~~~

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_defer` | function | [include/flashvm/fre.h:227](../include/flashvm/fre.h#L227) |
| `fvm_fre_extension_defer_ane` | function | [include/flashvm/fre.h:235](../include/flashvm/fre.h#L235) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
