# fvm_ane_read_library

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.md) binds the verified ANE library pair to host callbacks.

[Русский](FVM_ANE_READ_LIBRARY.ru.md) · [AIR runtime](AIR_RUNTIME.md#ane-library) · [Read the descriptor](FVM_ANE_READ_DESCRIPTOR.md) · [Select a platform](FVM_ANE_SELECT_PLATFORM.md)

[R55 · FRE callbacks and revocable functions](FRE_ADAPTER.md).

A host can inspect an ActionScript library or a native image before deciding
whether to import an AIR extension. Pass the extension ID expected by the
application. FlashVM reads the descriptor from the same ANE, checks that ID
and the exact platform, then copies the selected member after validation.
No context, installed extension, filesystem access or code execution is needed.

## Syntax

```c
#include "flashvm/ane.h"

FVM_Result fvm_ane_read_library(const void *archive, size_t archive_size,
    FVM_ANESpan extension_id, FVM_ANESpan platform, FVM_ANELibraryKind kind,
    void *output, size_t capacity, size_t *written);
```

Link the C89 host with the `flashvm` target, which includes the AVM2 verifier
and links bundled zlib. Each argument is required. There are no flags.

| Parameter | Meaning |
| --- | --- |
| archive, archive_size | Non-null contiguous ZIP32 ANE and exact byte length including the end record and comment. |
| extension_id | Expected descriptor id, passed as data and size in bytes, excluding any C terminator. |
| platform | Exact case-sensitive platform name as a byte span. A request for `default` must be explicit. There is no fallback. |
| kind | [FVM_ANE_ACTIONSCRIPT](../include/flashvm/ane.h#L93) selects `library.swf`. [FVM_ANE_NATIVE](../include/flashvm/ane.h#L94) selects the declared nativeLibrary. |
| output, capacity | Non-null writable caller buffer and positive available bytes. Capacity must cover the entire ZIP-decoded member. |
| written | Non-null separate writable size_t outside all buffers. Receives the exact member size in bytes on success. |

Both selectors are case-sensitive tokens of 1 to 262,144 ASCII bytes.
Letters, digits, dot, underscore and hyphen are accepted except for the whole
tokens `.` and `..`. The host supplies no path. Inputs are borrowed for this
synchronous call. Keep them stable until the final copy. The output may overlap
a writable archive, in which case success overwrites that part of the archive.
The caller owns the copied bytes. No terminator is added. No reference is kept
after return. Independent calls on different threads can use separate buffers.
There are no callbacks or cancellation points.

## Member selection and limits

The [ZIP reader](../src/capi/ane_archive.c) requires one exact
`META-INF/ANE/extension.xml` and one exact selected path
`META-INF/ANE/<platform>/<filename>`. Both records must have consistent local
and central headers, nonempty payloads, correct CRC-32 and disjoint local
ranges, including extras and any 12- or 16-byte streaming trailer. Only stored
and raw DEFLATE entries are supported. Other payloads are left unread.

| Quantity | Inclusive limit |
| --- | --- |
| ZIP32 central records | 65,534. The next value is a ZIP64 marker. |
| ZIP end comment and selected path | 65,535 bytes each. The path includes the prefix and separators. |
| Descriptor | 512 KiB packed, 256 KiB decoded, up to 128 distinct platforms in the [supported XML subset](FVM_ANE_SELECT_PLATFORM.md). |
| Selected library | 65 MiB packed ([FVM_ANE_PACKED_LIMIT](../include/flashvm/ane.h#L86)), 64 MiB decoded ([FVM_ANE_LIBRARY_LIMIT](../include/flashvm/ane.h#L85)). |
| SWF decoder | Separate 64 MiB [FVM_SWF_DEFAULT_LIMIT](../include/flashvm/swf.h#L15) for the declared SWF length and the decoder's existing work limits. |

Packed lengths must fit unsigned int and decoded lengths must leave room
for one more byte in that type. Each DEFLATE member needs its decoded size
plus one scratch byte and zlib state. The decoded descriptor can remain live
during library validation. The path needs its length plus one byte. SWF
verification also uses temporary decoder and AVM2 storage. The capacity
parameter limits the copy, not total working memory.

### ActionScript

The [SWF check](../src/capi/ane_swf.cpp) requires a supported AVM2 movie
containing at least one verified ABC block. It uses the existing Player SWF
9–43 subset and recognizes AIR SWF 44, 50 and 51 for inspection only.
FWS, CWS and ZWS follow the [normal decoder](../src/swf/parser.cpp), including
the SWF 13 minimum for ZWS. The result preserves the original SWF bytes,
including any inner compression. The temporary plan is discarded. No movie
is installed and the host's runtime admission policy is unchanged.

### Native image

A non-default applicationDeployment must specify a nativeLibrary filename
other than `library.swf`. The [native reader](../src/capi/ane_binary.c) checks
the bytes against the requested target independently of the inspecting host.

| Exact platform | Expected image |
| --- | --- |
| Linux-x86-64, Linux-ARM64 | Little-endian ELF64 ET_DYN for x86-64 or AArch64 respectively. |
| Windows-x86 | PE32 DLL for i386. |
| Windows-x86-64, Windows-ARM64 | PE32+ DLL for x86-64 or ARM64 respectively. |

ELF accepts the System V or GNU OS ABI with ABI version zero. It checks
bounded file ranges, executable load content and one mapped dynamic table
ending in DT_NULL. Extended numbering, PT_INTERP and the DF_1_PIE flag are
unsupported. PE requires 1–96 sections, executable file-backed content,
nonoverlapping section ranges and power-of-two file alignment from 512 to
65,536 bytes. Section alignment must be a power of two at least as large as
file alignment, and equal to it below 4,096 bytes. See the
[layout constants](../src/capi/ane_binary_private.h).

Passing these checks does not establish trust, signature validity, OS loader
compatibility or FRE compatibility. The reader does not resolve dependencies,
inspect FRE exports, invoke an initializer or finalizer, or register functions.

## Results

- [FVM_OK](../include/flashvm/flashvm.h#L44) means the complete selected member was copied and written was set.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers null pointers, invalid selectors, an unknown
  kind, zero capacity or insufficient space. There is no size-only query.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) covers a missing descriptor, different ID, absent platform
  or missing exact member.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) covers split or ZIP64 markers, encryption, unsupported ZIP
  flags or methods, unsupported SWF or missing AVM2 code, unsuitable native
  deployment, unsupported target, incompatible image kind or machine.
- [FVM_ERROR](../include/flashvm/flashvm.h#L45) covers malformed ZIP or XML, duplicate selected paths, overlapping
  records, bad CRC, oversized paths or members, invalid SWF framing and
  malformed native headers or ranges.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) covers failed allocations and exhausted SWF decoder budgets.

Every failure preserves both output and written. Discard any previous contents
of the buffer as a result of this request.

## Example and checks

This C89 helper expects a complete in-memory ANE matching the generated test
descriptor. It gives the default ActionScript member a 1 MiB output budget.

```c
#include "flashvm/ane.h"
#include <stdio.h>
#include <stdlib.h>

FVM_Result inspect_library(const void *archive, size_t size)
{
    FVM_ANESpan id = {"org.flashvm.library", sizeof("org.flashvm.library") - 1};
    FVM_ANESpan target = {"default", sizeof("default") - 1};
    size_t capacity = 1024UL * 1024UL;
    size_t written = 0;
    void *bytes = malloc(capacity);
    FVM_Result result;
    if (!bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_ane_read_library(archive, size, id, target,
        FVM_ANE_ACTIONSCRIPT, bytes, capacity, &written);
    if (result == FVM_OK)
    {
        printf("SWF bytes = %lu\n", (unsigned long)written);
    }
    free(bytes);
    return result;
}
```

From a build directory configured for FlashVM with FVM_BUILD_TESTS enabled,
use CMake 3.10 or later. Each CTest case should pass.

```sh
cmake --build . --target flashvm_tests_ane_library
cmake --build . --target flashvm_tests_ane_binary
ctest -R '^flashvm_tests_ane_(library(_dso)?|binary)$' --output-on-failure
```

The [archive test](../tests/ane_library.cpp) generates SWF 9, 44, 50 and 51
members in memory. On supported 64-bit Linux builds the additional DSO test
packs a locally built shared library and checks correct and mismatched targets.
The [binary test](../tests/ane_binary.c) also accepts a local library path
followed by its exact platform name, for example
`./flashvm_tests_ane_binary ./libfvm_native_module_fixture.so Linux-x86-64`
in the Linux x86-64 build. Evidence includes a Linux x86-64 ELF shared object
and GNU ld-produced Windows x86 PE32 and x86-64 PE32+ headers. ARM64 coverage
uses synthetic headers. These checks do not demonstrate native execution on
Windows or ARM64.

[Selection implementation](../src/capi/ane_library.c) · [Public header](../include/flashvm/ane.h)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ANE_ACTIONSCRIPT` | enum constant | [include/flashvm/ane.h:93](../include/flashvm/ane.h#L93) |
| `FVM_ANE_LIBRARY_LIMIT` | macro / define | [include/flashvm/ane.h:85](../include/flashvm/ane.h#L85) |
| `FVM_ANE_NATIVE` | enum constant | [include/flashvm/ane.h:94](../include/flashvm/ane.h#L94) |
| `FVM_ANE_PACKED_LIMIT` | macro / define | [include/flashvm/ane.h:86](../include/flashvm/ane.h#L86) |
| `fvm_ane_read_library` | function | [include/flashvm/ane.h:110](../include/flashvm/ane.h#L110) |
| `FVM_ANELibraryKind` | enum | [include/flashvm/ane.h:91](../include/flashvm/ane.h#L91) |
| `FVM_ANESpan` | struct | [include/flashvm/ane.h:42](../include/flashvm/ane.h#L42) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SWF_DEFAULT_LIMIT` | macro / define | [include/flashvm/swf.h:15](../include/flashvm/swf.h#L15) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
