# fvm_text_layout_line_unjustified_advance

[Русский](FVM_TEXT_LAYOUT_LINE_UNJUSTIFIED_ADVANCE.ru.md) · [Text layout](TEXT_LAYOUT.md) · [Justification](TEXT_JUSTIFY.md) · [FTE](AVM2_FTE_SPACE_JUSTIFIER.md)

Read a line's natural logical width in pixels before interword expansion.
Include [flashvm/text_layout.h](../include/flashvm/text_layout.h) and link FlashVM.

```c
FVM_Result fvm_text_layout_line_unjustified_advance(
    const FVM_TextLayout *layout, size_t index, double *out);
```

- layout: non-null borrowed immutable successful layout; keep it alive.
- index: zero-based line index below its line_count.
- out: writable double for the result, does not own anything.

[FVM_OK](../include/flashvm/flashvm.h#L44) writes the natural width. Trailing U+0020 advances trimmed by the
justifier are not included. Other alignments give the same width as
the line's advance. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) leaves out unchanged for a null
argument or invalid index. No allocation, guest call, input modification or
blocking I/O. Concurrent immutable queries are allowed until owner destroys
the layout; caller coordinates its lifetime.

For an original 40px test font, A and V advance 24px each and a space 12px.
With justification and width 90px, "A V" is naturally 60px; the placed
width is 90px in [FVM_TEXT_ALIGN_JUSTIFY_ALL](../include/flashvm/text_layout.h#L29). The [C test](../tests/text_layout_justify_all.c)
checks both modes, positions and unchanged invalid query output.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_TEXT_ALIGN_JUSTIFY_ALL` | enum constant | [include/flashvm/text_layout.h:29](../include/flashvm/text_layout.h#L29) |
| `fvm_text_layout_line_unjustified_advance` | function | [include/flashvm/text_layout.h:200](../include/flashvm/text_layout.h#L200) |
| `FVM_TextLayout` | struct | [src/capi/text_layout_snapshot.inc:16](../src/capi/text_layout_snapshot.inc#L16) |
<!-- source-links:end -->
