# fvm_fre_extension_defer_ane

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo and ExtensionInfo.load](AIR_EXTENSION_INFO.md) expose registration status, descriptor text and on-demand activation. For translations the first nonempty XML entry in document order wins.

[Русский](FVM_FRE_EXTENSION_DEFER_ANE.ru.md) · [FRE](FRE_ADAPTER.md) · [fvm_fre_extension_defer](FVM_FRE_EXTENSION_DEFER.md) · [fre.h](../include/flashvm/fre.h) · [C](../src/capi/ane_library.c)

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_defer_ane(FVM_Context *owner, const void *archive,
    size_t archive_size, const FVM_FREBinding *binding, size_t guest_limit,
    FVM_FREExtension **out);
~~~

Supply archive_size bytes of ZIP32 and an independent image reference with host callbacks in binding. Registration uses the [same checks](FVM_FRE_EXTENSION_OPEN_ANE.md) of the descriptor, version, platform, library.swf and every native image byte. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) indicates a mismatch, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) includes unsupported deployment types. Reader errors propagate. The ID comes from binding->id. Keep archive and buffers readable through return. The host checks provenance and ABI. Verification executes no archive code. See the [library test](../tests/ane/fre_binding.inc).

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
| `fvm_fre_extension_defer` | function | [include/flashvm/fre.h:247](../include/flashvm/fre.h#L247) |
| `fvm_fre_extension_defer_ane` | function | [include/flashvm/fre.h:255](../include/flashvm/fre.h#L255) |
| `FVM_FREBinding` | struct | [include/flashvm/fre.h:71](../include/flashvm/fre.h#L71) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
