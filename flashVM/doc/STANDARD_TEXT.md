# ActionScript text bridge (Flash 6–8 subset)

Password display and restrict filtering are supported for device TextFields.
See [authored text and input](SWF_AUTHORED_TEXT.md).

An authored TextField can use an embedded SWF face and switch between embedded
and registered device outlines through `embedFonts`.
[Embedded outlines](SWF_AUTHORED_TEXT.md#embedded-outlines-in-a-textfield)

bottomScroll now joins the native edit event trigger; folded descriptor discovery consumes shared work before publication: [contract](TEXT_VISIBLE_EVENTS.md).


Text assignment, replaceText and current setTextFormat now notify changed effective scroll ranges through the [edit transaction](TEXT_EDIT_EVENTS.md). Future formatting and unchanged tuples stay silent.


Dimension and layout-policy changes now notify onScroller when effective positions or maxima change; see [geometry admission and transaction](TEXT_GEOMETRY_EVENTS.md). Text/style events extend this through TEXT_EDIT_EVENTS.md; input remains open.


Bounded uniform-field scrolling is now supported through scroll/hscroll and the
read-only maxscroll/maxhscroll/bottomScroll properties, plus a copied native
viewport observation. See [scroll geometry and transfer contract](TEXT_SCROLL.md).
Contours include scroll displacement and remain host-clipped. Explicit offset
changes support [onScroller and listeners](TEXT_SCROLL_EVENTS.md); reflow outside
native setters remains open. See [authored SWF text](SWF_AUTHORED_TEXT.md) for HTML font runs and their wrapping limits.


Native _x/_y and left/center/right automatic anchors are supported within the [bounded geometry contract](TEXT_AUTOSIZE.md). Other display transforms remain unsupported.

The opt-in [`fvm_standard_text_install`](../include/flashvm/standard_text.h#L23) adds TextFormat/TextField class metadata
and a named TextFormat constructor. Install it separately from the initial
numeric library. It rejects conflicting bindings and validates registrations
on repeat calls. No libraries are downloaded or linked dynamically.

## Implemented surface

| Entry | Tested behavior |
| --- | --- |
| AVM1 NewObject / [fvm_construct](../include/flashvm/value.h#L232) | Dedicated named native constructor registry, ordered arguments, object-result validation |
| Native properties | Own/prototype getters and setters, original receiver binding, read-only ignored writes, GC-traced captures |
| new TextFormat | Thirteen positional parameters; missing properties are null; additional Flash 8 fields are initially null |
| TextFormat.getTextExtent | Six numeric metrics, optional measured wrapping, 4-pixel total gutter, font size and leading |
| TextField | text, multiline, wordWrap, _width, _height, textColor and read-only length/textWidth/textHeight |
| MovieClip.createTextField(name, depth, x, y, width, height) | Dynamic TextField returned and published by name and depth, painted in depth order with parent transforms and the field viewport |
| Formatting methods | Whole-field format writes, uniform getTextFormat character/range snapshots, independent current/future snapshots |
| replaceText | UTF-16 range replacement, insertion/deletion, transactional validation and layout invalidation |
| Geometry | Independent editable text-field outline including the 2-pixel origin gutter |

The naming/constructor order, null formatting properties and extent gutter
contract follow the [Adobe AS2 TextFormat reference mirror](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html).
The field API surface follows the [Adobe AS2 TextField reference mirror](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html).
These references do not establish complete Flash behavior or pixel parity for
this implementation. Native unhinted external font metrics define the current
geometry; SWF DefineFont/DefineText/DefineEditText integration is not implemented.

## Fonts and ownership

Register TTF/OpenType bytes by name with [fvm_standard_text_register_font](../include/flashvm/standard_text.h#L29). Input
is copied and validated. A context holds at most 16 named faces / 64 MiB of source
bytes until destruction. Names are at most 255 bytes; duplicate registration
rejects replacement. The first regular registration sets the default. Size
selects a new unhinted FreeType face through
the tested native font API. Registries are context-local and are not implicitly
copied into ActionScript worker contexts.

On the first TextField creation that needs a default family without one registered,
FlashVM opens `/fonts/default.ttf` through the context's mounted filesystem.
The file is validated and registered as `device` in that context. Hosts that
register a default face before creating fields supply it through the same cache.
[Default face loader](../src/standard/text_create.inc)

Create a field through [fvm_textfield_create](../include/flashvm/standard_text.h#L49), then publish it with [fvm_set_global](../include/flashvm/value.h#L129)
or keep it pinned/rooted. It is a GC-owned native resource, not a MovieClip
child/depth entry. [fvm_textfield_path](../include/flashvm/standard_text.h#L91) returns an independent path that survives
collection of the field and destruction of the context. The host draws or masks
it with AGG/Cairo through path.h and chooses the color, e.g. from textColor.
The exported contours are not clipped to the field rectangle.

With a registered default font, `MovieClip.createTextField` retains the new
field in the clip's display list. The raster renderer uses `textColor` and
clips the glyphs to the field's viewport after the parent transform. Replacing
the depth withdraws the old binding. This path covers dynamic display text.
Direct mouse targeting, text bounds in MovieClip queries, and Flash's input
editing and selection behavior remain outside this integration.

Setter text values are copied into context-owned strings. Previously returned
text string snapshots remain valid until context destruction, even after later
text assignments or field collection. Object pointers, unlike these strings,
require a live GC root/pin. Constructor/accessor captures are traced, including
prototype accessors; replacing registrations drops previous capture roots.
Callbacks run under the native guard and cannot reenter GC. Callback exceptions
are contained at the C API boundary. Objects with native accessors remain
unsupported for channel graph transfer rather than losing their callbacks.

## Formatting and layout policy

Applied formatting currently supports font, size (1–4096), RGB color, left /
center / right alignment, and leading. Leading is added to ascent + descent;
negative leading is accepted when resulting baseline spacing stays positive.
Explicit null/undefined properties preserve the previous style. Pair kerning is
explicitly selectable, with the AS2 disabled default; both current/future field
styles and transfers preserve it. [Current contract](TEXT_KERNING.md). Signed fractional letterSpacing is supported for the bounded one-glyph-per-scalar subset
([contract](TEXT_SPACING.md)); complex tracked clusters remain UNSUPPORTED. Bullets and hyperlinks are rejected
when the format is applied or measured. Storing these values in TextFormat is
allowed; silent simulated rendering of them is not.

bold/italic select explicitly registered real family faces, including their combined
slot. Missing faces return NOT_FOUND with no synthetic fallback; current/future
formats and transfers preserve the selection. [Contract](TEXT_FONT_VARIANTS.md).

Uniform underline now uses the embedded font's scaled center/thickness. It is
Boolean in current/future field snapshots, preserves layout advances and appends
owned line bars during path export. Missing metrics are explicitly UNSUPPORTED.
Use nonzero fill for combined contours. [Contract and evidence](TEXT_UNDERLINE.md).

setTextFormat changes current text; setNewTextFormat changes future text.
Replacing text uses a copy of the future format. get methods return independent
TextFormat objects. Uniform snapshots report `bullet = false` and empty
`url` and `target` values. A field created by `createTextField` starts with
zero leading.
Character-range formatting writes remain UNSUPPORTED. Numeric formatting
uses the existing primitive ToNumber subset; text requires a UTF-8 string and
multiline/wordWrap require booleans. Full AS coercion and SWF-version gating are
not claimed. RGB colors are integral 0..0xffffff; dimensions are finite
0..1,000,000. Unknown user properties remain ordinary object data.

Wrapping is enabled when both multiline and wordWrap are true, within width-4.
For nonpositive inner width, a 1/64-pixel wrapping width still makes progress.
Without wrapping, center/right alignment is applied when exporting contours.
Metrics exclude alignment offsets and gutters. _height stores the field box;
it does not clip or resize glyphs; scroll/hscroll supply the separate contour translation. Hard line separators in single-line
layout return UNSUPPORTED rather than inventing untested Flash behavior.
length counts UTF-16 code units, while native shaping clusters remain UTF-8
byte positions. See TEXT_LAYOUT.md for greedy wrapping, whitespace, work limits
and script-itemization restrictions. Tabs/soft hyphens and unsupported layout
requests can be stored as text but fail when measured/exported.

Known unsupported display/input properties (html/htmlText, border,
background, selectable, antialias settings,
filters and display transforms) explicitly return UNSUPPORTED on access/write.
Likewise replaceSel and display-node methods are blocked.
There is no timeline, MovieClip.createTextField, HTML parser, styled spans,
selection/caret/input editing, font fallback or
complete display list in this checkpoint. Direct new TextField is unsupported;
host construction is the explicit temporary bridge.

## Text editing and range reads

`replaceText(beginIndex, endIndex, newText)` replaces the half-open range
`[beginIndex,endIndex)`. Equal indices insert, and an empty replacement deletes.
Both endpoints must be finite nonnegative integers within `length`; reversed,
fractional or out-of-bounds ranges return INVALID_ARGUMENT. Indices use UTF-16
code units, not UTF-8 byte offsets. A boundary inside a supplementary character's
surrogate pair returns UNSUPPORTED: isolated surrogates cannot currently be
stored in the scalar-only UTF-8 TextField storage (the general VM String can retain them). This restriction also applies to
format reads. No clamping, fractional truncation or complete AS coercion is claimed.

Replacement strings must represent complete Unicode scalars. Adjacent high/low WTF-8 units are normalized as described below. Result limits remain 4096 Unicode
scalars / 16384 bytes. Resource-limit failures return UNSUPPORTED. Allocation
and validation finish before committing text/style changes; failed edits retain
text and cached layout. Successful edits invalidate cached measurement/contours;
previously returned text snapshots and exported paths remain independent.
Aliasing a replacement with an old text snapshot is supported.

The current uniform format is preserved while editing a nonempty field. An
insertion into an empty field uses the future format. This explicit interim
policy does not prove Flash insertion-point formatting parity. Different styled
spans, selection, input events, CSS and HTML editing remain unimplemented.

`getTextFormat(beginIndex)` and `getTextFormat(beginIndex,endIndex)` now return
independent snapshots of the uniform current style for a nonempty valid range.
The single-index overload addresses one UTF-16 unit and therefore cannot select
only half of a supplementary character. Empty/out-of-range reads return
INVALID_ARGUMENT. Partial
`setTextFormat` writes and argument-bearing `getNewTextFormat` stay UNSUPPORTED.

The AS2 reference establishes the half-open range and overload signatures;
edge handling and the limitations above describe FlashVM's tested contract,
not behavior validated against a complete Flash player. The C89 embedding
example executes edits and reads; `editing.as` describes the corresponding
host-published AS2 usage. Its source is illustrative, not compiler-corpus evidence.
`tests/standard_textfield_editing.c` separately exercises AVM1 CallMethod.

## Profiles and example

FONTS enables font registration, measurement and field creation; NO_FONTS still
supports TextFormat construction/property storage, and reports UNSUPPORTED for
font operations. NO_GRAPHICS retains measurement and editable paths.
examples/embedding/standard_text/main.c demonstrates the complete supported
host flow. tests/standard_textformat.c constructs/calls from AVM1;
tests/standard_textfield.c uses AVM1 GetMember/SetMember and tests resource GC.
Native constructor/accessor tests are in tests/native_properties.c.
See STANDARD_TEXT_CHECKPOINT.md for build/test evidence and mirror status.

v0.393–v0.396: counted NUL content now survives editing, layout and graph
transport; formatting keywords use full counted values; restore enforces the
native text envelope; identical loaded assignments preserve current formatting.
See [counted text and checks](TEXTFIELD_COUNTED_TEXT.md).

## Automatic field geometry (v0.845–0.852)

TextField.autoSize supports none/left and false/true. Edits and current formatting fit dimensions before publication; wordWrap preserves width while fitting height. Future format changes stay independent. Transfers retain mode, validate measured dimensions and upgrade retired rootless built-in stubs. Center/right, manual height and unwrapped width writes while active remain UNSUPPORTED. [Contract and evidence](TEXT_AUTOSIZE.md).

SWF8 `align="justify"` is supported for bounded LTR paragraphs with unambiguous ASCII-space clusters. Current/future formatting, snapshots and graph transfer retain it. Final/hard-ended lines remain natural; bidi and general Unicode justification remain unsupported. [Contract and evidence](TEXT_JUSTIFY.md).

Paragraph leftMargin/rightMargin/blockIndent now accept bounded nonnegative integers and affect wrapping, alignment, automatic fitting and graph transfer. [Contract and limits](TEXT_INSETS.md).

First-line integer indent now affects each nonempty hard paragraph, intrinsic width, paths and fitting. Hanging values require SWF8 and sufficient left inset. [Contract and native API](TEXT_INDENT.md).

Explicit tabStops Arrays now copy bounded increasing integer positions into current/future styles. Tabs retain real advances and empty outlines, work with wrapping/tracking/indent and transfer independently. Default stops now use four declared average font widths; see [default contract](TEXT_DEFAULT_TABS.md). Bidi tab paragraphs and wrapped justify remain unsupported. [Contract](TEXT_TABS.md).
### Password geometry and Unicode (0.2792)

Password layout contains one displayed ASCII mask glyph per original Unicode
scalar, retaining CR/LF. Its byte offsets therefore differ from the original
UTF-8 offsets. Pointer insertion positions and `getCaretX` (scalar indices),
active preview and inactive retained selection now use the same display
coordinate space. Logical selection and public AS3 indices still count UTF-16
units; text is neither modified nor exposed by the preview. The regression
compares mixed ASCII, Cyrillic, CJK, a supplementary symbol and CR/LF against a
literal mask field, including pointer positions and actual path commands.

This is a common native correction, not a version gate or complete historical
Flash Player 13 supplementary-character parity. In particular, scalar-only
editing boundaries inside a surrogate pair remain unsupported.
[Regression source](../tests/textfield_password_unicode.cpp) ·
[R24](SWF24_SUBSET.md).
### Adjacent UTF-16 units (0.2793)

The internal VM String may retain UTF-16 surrogate units as WTF-8 bytes.
A TextField accepts a valid adjacent high/low pair and converts it to one
strict UTF-8 supplementary scalar at the common native boundary for
`text`, `htmlText`, `replaceText` and `restrict`. The HTML parser sees
normalized bytes before computing format ranges. Embedded NUL is retained;
isolated or reversed surrogates remain an invalid argument. Pair-splitting
edit endpoints still return UNSUPPORTED. Canonical output, not its temporary
six-byte representation, counts towards the 16 KiB field / 64 KiB HTML byte
limits; raw input is bounded at 1.5 times the applicable limit before conversion.
Failure leaves the old field or restriction unchanged.

[Native regression](../tests/textfield_surrogate_pairs.cpp) checks these
conditions and the full 4096 supplementary-scalar limit;
[guest regression](../tests/avm2_text_surrogate_pairs.cpp) assembles ABC using
String.fromCharCode, assignment and replacement in SWF23/24 with actual
interpreter/JIT entries and traced-string collection. FP13's
[historical announcement](https://community.adobe.com/questions-638/4-8-2014-release-flash-player-13-700183)
identifies supplementary TextField support; exact Player rendering, format and
editing parity still requires historical and platform acceptance.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_construct` | function | [include/flashvm/value.h:232](../include/flashvm/value.h#L232) |
| `fvm_set_global` | function | [include/flashvm/value.h:129](../include/flashvm/value.h#L129) |
| `fvm_standard_text_install` | function | [include/flashvm/standard_text.h:23](../include/flashvm/standard_text.h#L23) |
| `fvm_standard_text_register_font` | function | [include/flashvm/standard_text.h:29](../include/flashvm/standard_text.h#L29) |
| `fvm_textfield_create` | function | [include/flashvm/standard_text.h:49](../include/flashvm/standard_text.h#L49) |
| `fvm_textfield_path` | function | [include/flashvm/standard_text.h:91](../include/flashvm/standard_text.h#L91) |
<!-- source-links:end -->
