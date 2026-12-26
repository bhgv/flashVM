# SWF 10 · [FontDescription](AVM2_SWF10_FONT_DESCRIPTION.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.md) · flash.text.engine options

[Русский](AVM2_SWF10_TEXT_OPTIONS.ru.md) · [Tutorial](../examples/actionscript/swf10_text_options/README.md) · [Embedded CFF](AVM2_SWF10_FONT4.md) · [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.md)

To identify a font, compare `face.fontType` with `FontLookup.EMBEDDED_CFF`. Here `face` is one entry from `Font.enumerateFonts(false)`. Each class owns fixed String constants. For example, `FontWeight.BOLD` returns `"bold"`. Assignment raises ReferenceError 1074. The constant is visible to `in` and `hasOwnProperty` and is non-enumerable.

In SWF 9 a static reference to a class below fails admission before the first frame. To probe without a static dependency, use `ApplicationDomain.currentDomain.hasDefinition("flash.text.engine.FontLookup")`. It returns false in SWF 9. Requesting the missing class through `getDefinitionByName` raises ReferenceError 1065.

| Class | Static constant → string |
|---|---|
| `BreakOpportunity` | `ALL` → `all`, `ANY` → `any`, `AUTO` → `auto`, `NONE` → `none` |
| `CFFHinting` | `HORIZONTAL_STEM` → `horizontalStem`, `NONE` → `none` |
| `DigitCase` | `DEFAULT` → `default`, `LINING` → `lining`, `OLD_STYLE` → `oldStyle` |
| `DigitWidth` | `DEFAULT` → `default`, `PROPORTIONAL` → `proportional`, `TABULAR` → `tabular` |
| `FontLookup` | `DEVICE` → `device`, `EMBEDDED_CFF` → `embeddedCFF` |
| `FontPosture` | `ITALIC` → `italic`, `NORMAL` → `normal` |
| `FontWeight` | `BOLD` → `bold`, `NORMAL` → `normal` |
| `JustificationStyle` | `PRIORITIZE_LEAST_ADJUSTMENT` → `prioritizeLeastAdjustment`, `PUSH_IN_KINSOKU` → `pushInKinsoku`, `PUSH_OUT_ONLY` → `pushOutOnly` |
| `Kerning` | `AUTO` → `auto`, `OFF` → `off`, `ON` → `on` |
| `LigatureLevel` | `COMMON` → `common`, `EXOTIC` → `exotic`, `MINIMUM` → `minimum`, `NONE` → `none`, `UNCOMMON` → `uncommon` |
| `LineJustification` | `ALL_BUT_LAST` → `allButLast`, `ALL_INCLUDING_LAST` → `allIncludingLast`, `UNJUSTIFIED` → `unjustified` |
| `RenderingMode` | `CFF` → `cff`, `NORMAL` → `normal` |
| `TabAlignment` | `CENTER` → `center`, `DECIMAL` → `decimal`, `END` → `end`, `START` → `start` |
| `TextBaseline` | `ASCENT` → `ascent`, `DESCENT` → `descent`, `IDEOGRAPHIC_BOTTOM` → `ideographicBottom`, `IDEOGRAPHIC_CENTER` → `ideographicCenter`, `IDEOGRAPHIC_TOP` → `ideographicTop`, `ROMAN` → `roman`, `USE_DOMINANT_BASELINE` → `useDominantBaseline` |
| `TextLineCreationResult` | `COMPLETE` → `complete`, `EMERGENCY` → `emergency`, `INSUFFICIENT_WIDTH` → `insufficientWidth`, `SUCCESS` → `success` |
| `TextLineValidity` | `INVALID` → `invalid`, `POSSIBLY_INVALID` → `possiblyInvalid`, `STATIC` → `static`, `VALID` → `valid` |
| `TextRotation` | `AUTO` → `auto`, `ROTATE_0` → `rotate0`, `ROTATE_180` → `rotate180`, `ROTATE_270` → `rotate270`, `ROTATE_90` → `rotate90` |
| `TypographicCase` | `CAPS` → `caps`, `CAPS_AND_SMALL_CAPS` → `capsAndSmallCaps`, `DEFAULT` → `default`, `LOWERCASE` → `lowercase`, `SMALL_CAPS` → `smallCaps`, `TITLE` → `title`, `UPPERCASE` → `uppercase` |

## Scope

These 18 classes expose 65 SWF 10 settings. Selecting `DEVICE` grants no system font access. The presence of `TextLineCreationResult.SUCCESS` says nothing about TextBlock line creation. The later `ALL_BUT_MANDATORY_BREAK` is outside this set. Use [native layout](TEXT_LAYOUT.md) for text and contours.

The interpreter and JIT share the [constant table](../src/avm2/display_options.cpp#L219), [version gate](../src/avm2/builtin_version.hpp#L27) and [class lookup](../src/avm2/display_options.cpp#L290). The VM owns the literals. No host resources are created. [SWF 9 probe](../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as) · [Static admission test](../tests/avm2_graphics_options_admission.cpp).
