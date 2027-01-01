# fvm_ane_select_platform

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo and ExtensionInfo.load](AIR_EXTENSION_INFO.md) expose registration status, descriptor text and on-demand activation. For translations the first nonempty XML entry in document order wins.

[Русский](FVM_ANE_SELECT_PLATFORM.ru.md) · [Read ANE descriptor](FVM_ANE_READ_DESCRIPTOR.md) · [AIR runtime](AIR_RUNTIME.md#ane-metadata)

[R55 · Read the selected ANE libraries](FVM_ANE_READ_LIBRARY.md).

Inspect AIR native-extension metadata without introducing dependence on the
managed ActionScript XML object model. The adapter can read the original
descriptor before a runtime exists. This limited reader is not a general XML
implementation and does not change the native FlashVM module ABI.

## Syntax

```c
#include "flashvm/ane.h"

FVM_Result fvm_ane_select_platform(const char *xml, size_t size,
    const char *platform, size_t platform_size, FVM_ANEInfo *info);
```

Link with flashvm. No context, file I/O, native module, or permissions needed.

| Parameter | Meaning |
| --- | --- |
| xml | Non-null borrowed UTF-8 bytes of the AIR extension descriptor. |
| size | Exact byte count, excluding any C-string terminator. Positive, up to 256 KiB. |
| platform | Non-null counted exact platform name, case-sensitive. Request default explicitly if desired. |
| platform_size | Byte count, positive, at most 256 KiB; portable ASCII token. |
| info | Separate writable [FVM_ANEInfo](../include/flashvm/ane.h#L60); initialize struct_size to sizeof([FVM_ANEInfo](../include/flashvm/ane.h#L60)). Must not overlap inputs. |

On success the output contains namespace_version (numeric namespace suffix),
id, version (versionNumber), exact platform, deployment ([FVM_ANE_APPLICATION](../include/flashvm/ane.h#L53) or
[FVM_ANE_DEVICE](../include/flashvm/ane.h#L54)), and optional native_library, initializer, finalizer. Each
[FVM_ANESpan](../include/flashvm/ane.h#L42) borrows original XML bytes: data is not NUL-terminated, size is in
bytes. Missing fields are null/zero. Keep the original XML buffer live and
unchanged while using the spans. The API does not allocate or retain it.

## Supported descriptor subset

- UTF-8 XML 1.0, optional BOM and XML declaration with or without an explicitly
  supported UTF-8 encoding, XML whitespace and comments.
- Root extension with default namespace
  `http://ns.adobe.com/air/extension/` followed by decimal version components.
  The namespace version is reported as text, not accepted as a runtime ABI.
- Exactly one nonempty id, one versionNumber with decimal version components,
  and one nonempty platforms list. Up to 128 distinct exact platform names.
  Optional name, description and copyright, with literal text or text xml:lang entries.
- Each platform has exactly one applicationDeployment or empty deviceDeployment.
  Application deployment admits unique optional nativeLibrary, initializer and
  finalizer. Default is AS-only and must not declare these native fields.
- Names, IDs, library filenames and initializer/finalizer values are restricted
  to letters A–Z/a–z, digits, dot, underscore and hyphen, excluding the complete
  tokens "." and "..". This excludes separators, Windows drive syntax and
  absolute paths. It is not a host filename or symbol validity check.
- Entity references (including predefined XML entities), CDATA, DTD, external
  resources, custom namespace prefixes, unknown elements and unsupported
  attributes are rejected. No Unicode normalization or entity substitution is
  performed. Display text may be plain UTF-8. More elaborate descriptors may
  require a later compatibility expansion.

The complete supported descriptor structure is checked, including unselected
platforms. Duplicate names are rejected even if the requested name is unique.
No automatic platform/default selection happens, and no library is looked up,
linked, or executed. No trust, signature or architecture/ABI inference.

## Results

[FVM_OK](../include/flashvm/flashvm.h#L44): exact requested platform selected. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): the supported,
well-formed descriptor has no exact match. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid
pointers, struct size, selector length or selector token. [FVM_ERROR](../include/flashvm/flashvm.h#L45): malformed,
unsupported structure, duplicate, invalid UTF-8, or descriptor/platform-count
budget. Either failure leaves the entire output unchanged. Calls are
synchronous and independent buffers can be inspected on different threads.

## Example

After obtaining xml and size as described in [fvm_ane_read_descriptor](FVM_ANE_READ_DESCRIPTOR.md),
the host can ask for metadata only:

```c
FVM_ANEInfo info = {0};
FVM_Result result;
info.struct_size = sizeof(info);
result = fvm_ane_select_platform((const char *)xml, size,
    "Windows-x86-64", sizeof("Windows-x86-64") - 1, &info);
if (result == FVM_OK)
{
    fwrite(info.id.data, 1, info.id.size, stdout);
    if (info.native_library.data)
    {
        fwrite(info.native_library.data, 1, info.native_library.size, stdout);
    }
}
```

Include stdio.h for output. The platform string is a request, not the current
architecture. An application can try the literal default in another call if
that is the host's policy; the native loader must not run a library solely
because its name was reported here.

The original source-only fixtures [ane_metadata.c](../tests/ane_metadata.c)
and [ane_archive.c](../tests/ane_archive.c) exercise selection, unselected bad
records, duplicate names, every truncated prefix of the fixture, exact count
limit and the archive-to-metadata path. Run:

```sh
cmake --build build --target flashvm_tests_ane_metadata
cmake --build build --target flashvm_tests_ane_archive
cd build
ctest -R '^flashvm_tests_ane_(metadata|archive)$' --output-on-failure
```

Schema context: [Adobe AIR Building Applications, native extensions](https://help.adobe.com/en_US/air/build/air_buildingapps.pdf).
Implementation: [metadata](../src/capi/ane_metadata.c), [strict XML subset](../src/capi/ane_xml.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ANE_APPLICATION` | enum constant | [include/flashvm/ane.h:53](../include/flashvm/ane.h#L53) |
| `FVM_ANE_DEVICE` | enum constant | [include/flashvm/ane.h:54](../include/flashvm/ane.h#L54) |
| `fvm_ane_read_descriptor` | function | [include/flashvm/ane.h:32](../include/flashvm/ane.h#L32) |
| `fvm_ane_select_platform` | function | [include/flashvm/ane.h:82](../include/flashvm/ane.h#L82) |
| `FVM_ANEInfo` | struct | [include/flashvm/ane.h:60](../include/flashvm/ane.h#L60) |
| `FVM_ANESpan` | struct | [include/flashvm/ane.h:42](../include/flashvm/ane.h#L42) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
