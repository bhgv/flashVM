# fvm_swf_font4_open

[Русский](FVM_SWF_FONT4_OPEN.ru.md) · [AVM2](AVM2_SWF10_FONT4.md) · [Layout](TEXT_LAYOUT.md)

Open an embedded OpenType CFF face from a DefineFont4 record in memory. An embedding host can inspect glyphs or lay out a caption before starting a VM. The interpreter and native JIT use this same C89 entry point via the Font implementation.

```c
#include <flashvm/swf_font4.h>

FVM_Result fvm_swf_font4_open(const unsigned char *body, size_t size,
                              double pixels, FVM_SWFFont4 *out);
```

| Argument | Contract |
|---|---|
| body | Borrowed bytes starting with the little-endian character ID. Omit the SWF record header. Supply an uncompressed tag body. |
| size | Exact body length in bytes, including ID, flags, name terminator and OpenType data. |
| pixels | Positive size up to 4096 pixels inclusive. |
| out | Required writable result separate from the input. Release an earlier font before reusing this structure. |

On [`FVM_OK`](../include/flashvm/flashvm.h#L44), `id`, `bold` and `italic` are copied. The NUL-terminated UTF-8 family name in `name` points into **body**. Copy the name before recycling that buffer. The independent `font` owns its bytes. Use one thread at a time per handle and call [`fvm_font_destroy`](../include/flashvm/font.h#L69) once. The operation is synchronous, allocates native memory and does not enter the VM, collect garbage or consult installed fonts.

```c
#include <flashvm/swf_font4.h>

/* EN: Return a glyph index, or zero on failure or absence.
 * RU: Вернуть индекс глифа либо ноль при ошибке или отсутствии. */
unsigned int lookup_a(const unsigned char *body, size_t size)
{
    FVM_SWFFont4 face;
    unsigned int glyph;
    if (fvm_swf_font4_open(body, size, 20, &face) != FVM_OK)
    {
        return 0;
    }
    glyph = fvm_font_char(face.font, 65);
    fvm_font_destroy(face.font);
    return glyph;
}
```

## Errors and bounds

A supplied output is cleared on failure. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) covers invalid arguments, zero ID, reserved flag bits, a missing or invalid name (1–255 UTF-8 bytes), truncated or conflicting tables and rejected font data. [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) covers a device-only request, disabled font support, more than 256 tables or over 32 MiB of font data. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) reports allocation failure.

The [reader](../src/swf/font4.cpp) checks the OTTO directory, nonempty distinct tables with disjoint ranges, a Unicode cmap, CFF, head, maxp, OS/2 and post. Supply hhea and hmtx or vhea, vmtx and VORG. FreeType opens the face and selects Unicode. This check does not certify every glyph program. The caller handles the SWF version and outer tag length.

[Header](../include/flashvm/swf_font4.h) · [Font API](../include/flashvm/font.h) · [C test with two lines and an independent path](../tests/swf_font4.c) · [AS3 tutorial](../examples/actionscript/swf10_font4/README.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_font_char` | function | [include/flashvm/font.h:93](../include/flashvm/font.h#L93) |
| `fvm_font_destroy` | function | [include/flashvm/font.h:69](../include/flashvm/font.h#L69) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_swf_font4_open` | function | [include/flashvm/swf_font4.h:34](../include/flashvm/swf_font4.h#L34) |
| `FVM_SWFFont4` | struct | [include/flashvm/swf_font4.h:16](../include/flashvm/swf_font4.h#L16) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
