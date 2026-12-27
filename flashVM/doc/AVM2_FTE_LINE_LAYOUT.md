# Native FTE line composition (R08)

[Русский](AVM2_FTE_LINE_LAYOUT.ru.md) · [API index](API_INDEX.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.md) · [reproducible tutorial](../examples/actionscript/swf10_font_metrics/README.md)

A document's logical UTF-16 content and its painted outline are different things. A supplementary scalar consumes two UTF-16 units, a CRLF consumes two units without a glyph, an ASCII tab advances to a stop without ink, and a glyph's outline is typically narrower than its advance. The native line compositor preserves all of these distinctions. It consumes an explicitly formatted TextElement or [homogeneous nested group](AVM2_FTE_GROUP_LAYOUT.md) and emits one independent, baseline-local geometric snapshot. The current [TextBlock adapter](AVM2_SWF10_TEXT_LINE.md) can commit that snapshot to a scene node only after successful composition.

[Mixed font faces and sizes](AVM2_FTE_MIXED_FACES.md) are admitted with common shaping policy. [Mixed colors and opacity](AVM2_FTE_MIXED_PAINT.md) use distinct native paint paths; other mixed policies remain open.

This is an **internal C90-compatible interface**, not a new export in the stable embedding SDK, and not itself the ActionScript TextLine object. The prototype shares the real native font lookup, font shaping, wrapping, tab layout and path code. The interpreter and native JIT create the same managed TextElement and ElementFormat records; the host can read both through the same C interface without a guest callback.

## Interfaces

### fvm_fte_font_request

Header: [fte_font_request.h](../src/avm2/fte_font_request.h). Parameters:

- `context`: caller's live VM context.
- `format`: rooted ElementFormat belonging to the context.
- `out`: unused output record. On success supplies the counted family, bold/italic mask, device/CFF choice and size in pixels.

The string borrows the description in the rooted format. Keep the format alive and unchanged through the consuming call. This entry does not allocate or discover a font. No guest code runs. On error the output is unchanged.

### fvm_avm2_open_fte_font

Header: [font_lookup.h](../src/avm2/font_lookup.h). Takes context, borrowing movie, counted family, style bitmask ([`FVM_TEXT_FONT_BOLD`](../include/flashvm/standard_text.h#L11), [`FVM_TEXT_FONT_ITALIC`](../include/flashvm/standard_text.h#L12)), embedded flag (0=device, 1=CFF), pixels in (0,4096] and an output pointer. It uses the same lookup as `getFontMetrics`: local/registered CFF or exact host device face, not system discovery or style substitution. On success the caller owns an independent `FVM_Font *` and destroys it with [`fvm_font_destroy`](../include/flashvm/font.h#L69). Missing face is [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49), disabled fonts [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). Invalid arguments, work and allocation failures propagate. The output is unchanged on failure.

### fvm_fte_compose_line

Header: [fte_line_layout.h](../src/avm2/fte_line_layout.h).

| Parameter | Meaning |
| --- | --- |
| `context`, `movie` | Owner thread and rooted movie of that context. |
| `element` | Rooted TextElement or [homogeneous GroupElement](AVM2_FTE_GROUP_LAYOUT.md) with counted text and a shared explicit locked ElementFormat. |
| `start` | UTF-16 offset in the full leaf/group, not in bytes; a scalar boundary, not inside CRLF. |
| `width` | Finite logical width 0–1,000,000 pixels. |
| `fit` | 0 rejects an oversized first grapheme; 1 allows progress with it. |
| `out` | Unused result storage; a successful line transfers a new owned path. |

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means the output record was written. Consult its `outcome` separately:

| Outcome | Meaning |
| --- | --- |
| [`FVM_FTE_LINE_SUCCESS`](../src/avm2/fte_line_layout.h#L22) | One line; `begin` and `length` count consumed UTF-16, including any hard break. The path is owned (possibly empty). |
| [`FVM_FTE_LINE_COMPLETE`](../src/avm2/fte_line_layout.h#L23) | No remaining text; no path. |
| [`FVM_FTE_LINE_INSUFFICIENT_WIDTH`](../src/avm2/fte_line_layout.h#L24) | No first line fits; no path, no consumed units. |

The success record has logical advance (including whitespace), requested width, ascent, descent, leading, RGB, alpha and a tab-presence flag. Its outline's y=0 is the roman baseline; x=0 is the left logical origin. It has no reference to the VM, layout or opened font. Release all owned paths using [`fvm_fte_line_layout_dispose`](AVM2_FTE_MIXED_PAINT.md#native-c90-api), even for an empty path; never overwrite an owning result. The composer itself never mutates the leaf, attaches a display object, or calls guest code.

Native failures leave the output unchanged, including [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) (foreign owner, invalid offset or width), [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) (profile, text or style not admitted), [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) (exact face missing), [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) (work exhausted), and [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). The complete source scan and output glyph traversal charge the shared execution budget; the underlying Unicode/shaping engine has its own scalar, glyph and trial-shaping limits.

## Call sequence

The example [DeviceMetricsMovie.as](../examples/actionscript/swf10_font_metrics/DeviceMetricsMovie.as) makes an explicit locked format and exposes its text leaf. The native test retrieves it from the real document, retains it, collects GC, then calls the composer. Given the original CFF fixture and 20 px, the first line contains A, a supplementary symbol and CRLF: five UTF-16 units, advance 24, ascent 16, descent 4. The second contains Cyrillic Б, a tab and A: three units, advance 48. A width of five rejects the first glyph unless fit is set; an offset in the surrogate pair or CRLF is rejected. The independent contour can be hit-tested and drawn with the existing vector renderer after the temporary layout was destroyed.

Minimal owner-thread code with a previously rooted movie and element:

```c
FVM_FTELineLayout line;
FVM_Result status = fvm_fte_compose_line(context, movie,
    element, 0, 100.0, 0, &line);
if (status == FVM_OK && line.outcome == FVM_FTE_LINE_SUCCESS)
{
    /* Use line.path relative to baseline; retain/copy as needed. */
    fvm_fte_line_layout_dispose(&line);
}
```

[Native checks](../tests/avm2_fte_line_checks.hpp) show the complete ownership, error checks, GC and raster verification. [Font resolver](../src/avm2/font_lookup.cpp) · [shared selectors](../src/avm2/fte_font_request.cpp) · [style admission](../src/avm2/fte_line_style.cpp) · [composer](../src/avm2/fte_line_layout.cpp).

## Admitted profile and remaining work

- One explicit format in a TextElement or [homogeneous group](AVM2_FTE_GROUP_LAYOUT.md), one exact face; horizontal roman baseline, LTR or [bidi with paragraph context](AVM2_FTE_ATOMS.md), common/none optional ligatures, on/off kerning, default tracking and baseline shifts, locale-driven shaping, and [default 36 px or explicit aligned tab grid](AVM2_FTE_START_TABS.md). Outlines use the existing unhinted vector pipeline; no claim of pixel equivalence to Adobe's CFF grid fitting.
- The complete leaf is bounded to 16,384 UTF-8 bytes / 4,096 Unicode scalars. Lone surrogates, split boundaries, unsupported layout and formatting reject instead of inserting fake glyphs. Single-face composition resolves the whole current paragraph and copies one line; mixed styles still use a bounded suffix. There is no incremental paragraph cache yet.
- [TextLine and block chain](AVM2_SWF10_TEXT_LINE.md) use the compositor; [atom and word snapshots](AVM2_FTE_ATOMS.md) now derive from the same shaped layout. Block-wide navigation and homogeneous group composition are available; next: mixed formats, inline graphics, complex profiles and mirrors.
- [SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.md) uses the same composer for allButLast/allIncludingLast with admitted mixed font/paint spans and explicit breaks, without tabs.
- R08 is not accepted yet: the native seam now serves real line objects, but does not close FTE compatibility.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_open_fte_font` | function | [src/avm2/font_lookup.cpp:241](../src/avm2/font_lookup.cpp#L241) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_Font` | struct | [src/capi/font_face.hpp:17](../src/capi/font_face.hpp#L17) |
| `fvm_font_destroy` | function | [include/flashvm/font.h:69](../include/flashvm/font.h#L69) |
| `fvm_fte_compose_line` | function | [src/avm2/fte_line_layout.cpp:437](../src/avm2/fte_line_layout.cpp#L437) |
| `fvm_fte_font_request` | function | [src/avm2/fte_font_request.cpp:14](../src/avm2/fte_font_request.cpp#L14) |
| `FVM_FTE_LINE_COMPLETE` | enum constant | [src/avm2/fte_line_layout.h:23](../src/avm2/fte_line_layout.h#L23) |
| `FVM_FTE_LINE_INSUFFICIENT_WIDTH` | enum constant | [src/avm2/fte_line_layout.h:24](../src/avm2/fte_line_layout.h#L24) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `FVM_FTE_LINE_SUCCESS` | enum constant | [src/avm2/fte_line_layout.h:22](../src/avm2/fte_line_layout.h#L22) |
| `FVM_FTELineLayout` | struct | [src/avm2/fte_line_layout.h:30](../src/avm2/fte_line_layout.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_TEXT_FONT_BOLD` | macro / define | [include/flashvm/standard_text.h:11](../include/flashvm/standard_text.h#L11) |
| `FVM_TEXT_FONT_ITALIC` | macro / define | [include/flashvm/standard_text.h:12](../include/flashvm/standard_text.h#L12) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
