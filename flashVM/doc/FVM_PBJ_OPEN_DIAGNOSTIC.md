# fvm_pbj_open_diagnostic

[Русский](FVM_PBJ_OPEN_DIAGNOSTIC.ru.md) · [PBJ decoder](PBJ_RECORDS.md) · [fvm_pbj_open](FVM_PBJ_OPEN.md)

Header: [flashvm/pbj.h](../include/flashvm/pbj.h). Library: flashvm. C90 / C++98; since 0.2607.

```c
FVM_Result fvm_pbj_open_diagnostic(const unsigned char *data, size_t size,
    FVM_Pbj **out, size_t *error_offset, FVM_PbjOpenIssue *issue);
```

Open an independent immutable record directory using exactly the same decoder,
ownership and result codes as [fvm_pbj_open](FVM_PBJ_OPEN.md). The optional
extra diagnostic allows the VM or embedding host to distinguish a missing
record payload from other rejected input without a second diagnostic scan.

| Parameter | Meaning |
| --- | --- |
| data, size | Borrowed contiguous bytes, 1–1,048,576, valid until return. |
| out | Required writable handle storage; receives an owned handle on success, otherwise unchanged. Close with [fvm_pbj_close](FVM_PBJ_CLOSE.md). |
| error_offset | Optional writable offset; contract identical to [fvm_pbj_open](../include/flashvm/pbj.h#L70). |
| issue | Optional writable enum storage, separate from other outputs and input. Unchanged on success, allocation failure or unsupported host byte width. |

| Diagnostic | Meaning |
| --- | --- |
| [FVM_PBJ_OPEN_TRUNCATED](../include/flashvm/pbj.h#L78) | Required bytes of a known record or its terminator are missing; also the observed one-byte NOP-at-EOF case. |
| [FVM_PBJ_OPEN_OTHER](../include/flashvm/pbj.h#L77) | Invalid arguments (including empty input), unsupported encoding, semantic framing or decoder-limit rejection. An unclosed IF with complete records belongs here. |

**Result:** unchanged from [fvm_pbj_open](../include/flashvm/pbj.h#L70): [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47),
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) or [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). NOP remains unsupported; no assumed
length for other NOP encodings. This diagnostic is not a general shader
semantic checker. No I/O, callbacks or shared mutable state.

The shared [ShaderData adapter](AVM2_SWF10_SHADER_DATA.md) uses it to select
EOFError #2030 versus ArgumentError #2004. The byte cursor and previously
published data are unchanged on rejection.

[Source-built C tutorial](../examples/embedding/pbj_records/README.md) ·
[AS3 example](../examples/actionscript/swf10_shader_data/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_open_diagnostic` | function | [include/flashvm/pbj.h:88](../include/flashvm/pbj.h#L88) |
| `FVM_PBJ_OPEN_OTHER` | enum constant | [include/flashvm/pbj.h:77](../include/flashvm/pbj.h#L77) |
| `FVM_PBJ_OPEN_TRUNCATED` | enum constant | [include/flashvm/pbj.h:78](../include/flashvm/pbj.h#L78) |
| `FVM_PbjOpenIssue` | enum | [include/flashvm/pbj.h:76](../include/flashvm/pbj.h#L76) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
