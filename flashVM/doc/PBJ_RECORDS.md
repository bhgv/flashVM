# Pixel Bender: native PBJ record decoder

[Русский](PBJ_RECORDS.ru.md) · [Roadmap R08](SWF13_3D_ROADMAP.md) · [Tutorial](../examples/embedding/pbj_records/README.md)

Pixel Bender bytecode (PBJ) is a distinct image-processing language; it is
not ABC, SWF bytecode or the Stage3D AGAL instruction set. The autonomous
FlashVM host needs a backend-neutral decoder before it can expose
ShaderData, dispatch a ShaderJob or connect ShaderFilter to the renderer.
This first native C90 layer neither executes instructions nor supplies those
ActionScript classes. It builds a private, immutable directory for later
semantic validation, instead of duplicating decoding in the interpreter/JIT
or treating PBJ bytes as native code.

## Structure and limits

[Header](../include/flashvm/pbj.h) · [Owner](../src/capi/pbj.c) · [Scanner](../src/capi/pbj_scan.c)

| Wire record | Admitted structure |
| --- | --- |
| A0/A2 | Type, zero-terminated key, typed payload. Floats/matrices use 4-byte cells, ints/bools use 2-byte cells, strings end in NUL. Metadata is associated with the latest register/texture declaration; before any declaration the owner is absent. |
| A1 | Any qualifier byte (2 output, all others input), type, 16-bit register, mask, zero-terminated name. Matrix masks are 2, 3 or 4; vector masks are nonzero low-nibble masks. Register type/width semantics remain unvalidated. |
| A3 | One-byte texture index, 1–4 channels, zero-terminated name. Duplicate indices reject. |
| A4/A5 | LE16 counted program name; four-byte version payload. |
| 01–3E | Eight-byte records except SELECT (33), which is sixteen bytes. Balanced IF/ELSE/ENDIF, no duplicate ELSE; resolve sample texture indices after the walk. Raw operand and padding bytes are preserved, not certified. |
| 00 or unknown | Explicitly unsupported. Public PBJ implementations disagree on NOP width (seven vs eight bytes); do not guess. |

The initial implementation uses at most 1,048,576 input bytes, 65,536
records, 64 nested IFs and 4,096 bytes per name/key. Counted strings are
bytes, not validated UTF-8. Metadata string *values* may occupy the
remaining input up to the byte limit. Input is copied once and scanned twice:
first count and then allocate exactly the directory length. It uses no
recursion, unaligned native reads, runtime VM objects or GPU dependencies.

Important: structural acceptance is **not** shader validity. Missing
executable output, version restrictions, operand-bank semantics,
opcode-specific masks, register bounds, numeric conversions, texture
sampling, resource accounting during execution, Unicode/metadata conversion
and Flash API/version binding remain future work. A standalone structurally
complete header is allowed. No AS or native JIT PBJ execution is claimed.

Next layer: [finite float plan execution](PBJ_FLOAT_PLAN.md). It separately validates a restricted semantic subset; this page describes the structural decoder only.

[Typed parameters and metadata](PBJ_INFO.md) above this decoder.

## C ABI

| Function | Contract |
| --- | --- |
| [fvm_pbj_open](FVM_PBJ_OPEN.md) | Copy input, validate framing, publish owned directory only on success. |
| [fvm_pbj_record_count](FVM_PBJ_RECORD_COUNT.md) | Read number of records without allocating. |
| [fvm_pbj_record](FVM_PBJ_RECORD.md) | Borrow original record bytes and optional name; output unchanged on failure. |
| [fvm_pbj_close](FVM_PBJ_CLOSE.md) | Release the owned copy and directory after all readers finish. |

## Format research and reproducible evidence

Wire facts cross-checked against the [Ruffle PBJ parser, pinned revision](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/render/pixel_bender/src/parser.rs) and [Haxe format Reader](https://github.com/HaxeFoundation/format/blob/6e41f83987139febbb078ca5056c9c2f395e99d9/format/pbj/Reader.hx).
They disagree about NOP padding; FlashVM deliberately rejects this record until
an independent fixture establishes its width. No source was imported.
The [native regression](../tests/pbj_records.c) constructs independent wire
records from semantic fields, exercises framing, truncation, ownership and
resource limits, and requires no checked-in PBJ binaries.
Historical Player equivalence and external compiler-generated PBJ are not yet
verified.

The same decoder can report [the exact rejection category](FVM_PBJ_OPEN_DIAGNOSTIC.md) without changing the existing C result codes.

All qualifier values are now accepted at framing level; the raw qualifier remains in each record. [Typed parameter interpretation](FVM_PBJ_PARAMETER_INFO.md) maps exactly 2 to output and all other bytes to input. [Last output](FVM_PBJ_LAST_OUTPUT.md) is a separate structural query, so a header-only directory without output is still accepted by the decoder.

The [preparation poll](PBJ_PREPARE_POLL.md) optionally interrupts both scans before a record without publishing an incomplete catalog or changing diagnostic outputs on callback refusal.

### Directory summary

Since 0.2628, the directory fill pass retains the last output index and
IF/SELECT bank-check result.
[fvm_pbj_last_output](FVM_PBJ_LAST_OUTPUT.md) and
[fvm_pbj_validate_control_banks](FVM_PBJ_VALIDATE_CONTROL_BANKS.md)
now take constant time without another traversal. An invalid bank does
not reject structural open; a refused fill never publishes a partial
summary. The pass and callback counts are unchanged.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_record` | function | [include/flashvm/pbj.h:148](../include/flashvm/pbj.h#L148) |
| `fvm_pbj_record_count` | function | [include/flashvm/pbj.h:140](../include/flashvm/pbj.h#L140) |
| `fvm_pbj_validate_control_banks` | function | [include/flashvm/pbj.h:161](../include/flashvm/pbj.h#L161) |
<!-- source-links:end -->
