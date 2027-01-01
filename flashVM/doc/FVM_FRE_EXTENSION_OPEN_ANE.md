# fvm_fre_extension_open_ane

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo and ExtensionInfo.load](AIR_EXTENSION_INFO.md) expose registration status, descriptor text and on-demand activation. For translations the first nonempty XML entry in document order wins.

**0.3111 · AIR 50/51.** For activation via `ExtensionContext.loadExtension(id, null)` the host can register a [verified ANE](FVM_FRE_EXTENSION_DEFER_ANE.md) or [FRE callbacks](FVM_FRE_EXTENSION_DEFER.md) ahead of time. Before activation createExtensionContext returns null and [fvm_fre_context_create](../include/flashvm/fre.h#L101) returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

[Русский](FVM_FRE_EXTENSION_OPEN_ANE.ru.md) · [FRE](FRE_ADAPTER.md) · [ANE](FVM_ANE_READ_LIBRARY.md) · [fre.h](../include/flashvm/fre.h) · [ane_library.c](../src/capi/ane_library.c)

~~~c
#include "flashvm/fre.h"

FVM_Result fvm_fre_extension_open_ane(FVM_Context *owner, const void *archive,
    size_t archive_size, const FVM_FREBinding *binding, FVM_FREExtension **out);
~~~

Call on the thread of a live owner. Link a C89 host with flashvm. Pass archive_size bytes of ZIP32 data, a host registration and a separate output. Set struct_size from the current header. Count name bytes without a terminating NUL. Keep buffers readable through return and callbacks callable through extension close. The host checks provenance, registration accuracy and ABI.

The applicationDeployment must match the exact id, versionNumber, platform, nativeLibrary and initializer. Supply both a finalizer name and a callback or omit both. Local records for the descriptor, library.swf and the native image on that platform must be disjoint. The ANE reader's ZIP, AVM2 and ELF or PE header limits apply. Supply independent reference bytes from the host in image and image_size up to 64 MiB. All bytes must match. This API performs no symbol lookup, file loading or SWF execution. Image equality alone does not establish trust.

[FVM_OK](../include/flashvm/flashvm.h#L44) writes a host-owned extension. Create a [context](FVM_FRE_CONTEXT_CREATE.md), [dispose](FVM_FRE_CONTEXT_DISPOSE.md) each context, then [close](FVM_FRE_EXTENSION_CLOSE.md) the extension. Failure leaves out unchanged. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid registration fields. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) covers version, name and content mismatches. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) includes default and deviceDeployment. ZIP, size limit, allocation and [FRE open](FVM_FRE_EXTENSION_OPEN.md) errors propagate. Archive validation failure never enters the initializer.

## Example without a finalizer

In the [test](../tests/ane/fre_binding.inc) a host callback returns 42. After context disposal the pinned function returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Run flashvm_tests_ane_library_dso through CTest on a supported platform for the real image case.

~~~c
#include "flashvm/fre.h"

FVM_Result register_demo(FVM_Context *owner, const void *archive, size_t size,
    const void *reference, size_t length, FREInitializer init, FVM_FREExtension **out)
{
    FVM_FREBinding binding = {0};
    binding.struct_size = sizeof(binding);
    binding.id.data = "org.flashvm.library";
    binding.id.size = sizeof("org.flashvm.library")-1;
    binding.version.data = "1";
    binding.version.size = 1;
    binding.platform.data = "Linux-x86-64";
    binding.platform.size = sizeof("Linux-x86-64")-1;
    binding.library.data = "demo.so";
    binding.library.size = sizeof("demo.so")-1;
    binding.initializer.data = "init";
    binding.initializer.size = 4;
    binding.image = reference;
    binding.image_size = length;
    binding.open = init;
    return fvm_fre_extension_open_ane(owner,archive,size,&binding,out);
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
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `FVM_FREBinding` | struct | [include/flashvm/fre.h:71](../include/flashvm/fre.h#L71) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
