# fvm_fte_compose_line_justified

[Русский](FVM_FTE_COMPOSE_LINE_JUSTIFIED.ru.md) · [SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.md) · [Base composition](AVM2_FTE_LINE_LAYOUT.md) · [Atom ownership](AVM2_FTE_ATOMS.md)

Compose a detached first line using the selected interword policy.
Internal C90 ABI in [fte_atoms.h](../src/avm2/fte_atoms.h), linked with FlashVM.
Not a stable standalone public SDK export.

```c
FVM_Result fvm_fte_compose_line_justified(FVM_Context *context,
    const struct FVM_AVM2Movie *movie, FVM_Object *element,
    size_t start, double width, int fit, int mode,
    FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms);
```

| Argument | Contract |
|---|---|
| context, movie | Live matching owner context and movie on its owner thread. |
| element | Rooted, same-context TextElement or styled GroupElement with explicit locked format and resolvable exact font. |
| start | UTF-16 scalar boundary, inclusive start of the remaining text. |
| width | Finite pixels in [0, 1000000]. |
| fit | 0: reject oversized first grapheme; 1: allow it for progress. |
| mode | [FVM_FTE_JUSTIFY_NONE](../src/avm2/fte_atoms.h#L92) (0), [FVM_FTE_JUSTIFY_NONFINAL](../src/avm2/fte_atoms.h#L93) (1), [FVM_FTE_JUSTIFY_ALL](../src/avm2/fte_atoms.h#L94) (2). The justified modes admit horizontal LTR with exact mixed faces/paints and common shaping policy, without tabs. NONFINAL expands a hard-break line if more text follows. |
| out, atoms | Non-null unused output storage; no owned handles supplied on successful replacement. |

On [FVM_OK](../include/flashvm/flashvm.h#L44), inspect outcome: SUCCESS transfers the owned outline/paint snapshot
and atom table; COMPLETE or INSUFFICIENT_WIDTH transfer no handles. The
`advance` and `unjustified_advance` fields measure the placed and natural
logical widths. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid handles, range or mode;
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) marks unimplemented profile/extent or unavailable font support;
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) signals missing exact face. Work and allocation errors propagate
as [FVM_ERROR](../include/flashvm/flashvm.h#L45) / [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Failed calls leave both outputs unchanged.

No guest code, chain mutation or retained managed pointers in the snapshot.
On owner thread, borrow input until return; immutable detached ink/atom data
may then be inspected independently. Destroy with [fvm_fte_line_layout_dispose](../src/avm2/fte_line_layout.h#L102)
and [fvm_fte_atom_table_destroy](../src/avm2/fte_atoms.h#L138) after readers finish.

See the [real C caller](../tests/avm2_fte_justify.cpp) for rooting and cleanup.
The companion [AS3 tutorial](../examples/actionscript/swf10_space_justifier/README.md)
builds the exact source font and compiles the movie using ASC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2Movie` | struct | [src/avm2/initializer.hpp:377](../src/avm2/initializer.hpp#L377) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_atom_table_destroy` | function | [src/avm2/fte_atoms.h:138](../src/avm2/fte_atoms.h#L138) |
| `fvm_fte_compose_line_justified` | function | [src/avm2/fte_atoms.h:113](../src/avm2/fte_atoms.h#L113) |
| `FVM_FTE_JUSTIFY_ALL` | enum constant | [src/avm2/fte_atoms.h:94](../src/avm2/fte_atoms.h#L94) |
| `FVM_FTE_JUSTIFY_NONE` | enum constant | [src/avm2/fte_atoms.h:92](../src/avm2/fte_atoms.h#L92) |
| `FVM_FTE_JUSTIFY_NONFINAL` | enum constant | [src/avm2/fte_atoms.h:93](../src/avm2/fte_atoms.h#L93) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `FVM_FTEAtomTable` | struct | [src/avm2/fte_atoms_snapshot.hpp:13](../src/avm2/fte_atoms_snapshot.hpp#L13) |
| `FVM_FTELineLayout` | struct | [src/avm2/fte_line_layout.h:30](../src/avm2/fte_line_layout.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
