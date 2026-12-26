# Text and graphics as FTE content leaves

[Русский](README.ru.md) · [Source](ContentElementMovie.as) · [Expected output](ContentElementMovie.trace.txt) · [ContentElement and TextElement API](../../../doc/AVM2_SWF10_CONTENT_ELEMENT.md)

## 1. Run

From the repository root on Linux, use C/C++ compilers, CMake, Ninja, Git, Java and Python 3. Skip the first three commands if the pinned ASC checkout is ready. This headless tutorial needs no device fonts; it demonstrates content state rather than layout.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_graphics_options_admission flashvm_tests_avm2_content_text
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-text/flashvm_tests_avm2_timeline \
  --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_content_element/ContentElementMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_graphics_options_admission --ruffle ruffle-asc \
  --swf-version 9 --expect-unsupported flashVM/examples/actionscript/swf10_content_element/ContentElementMovie.as
ctest --test-dir build-text -R '^flashvm_tests_avm2_content_text$' --output-on-failure
```


## 2. Follow the source and output

- Imports select the native classes; MovieClip starts the AS3 constructor on the first frame. A default TextElement returns null for text and rawText, -1 for its absent block index. A base-typed variable checks inheritance, native names and the abstract constructor.
- ElementFormat and EventDispatcher are retained managed values. Attachment locks the style. The adopted line verifies identities, rotation, UTF-16 length and NUL. Replacing a surrogate pair with a Cyrillic character reduces length from 6 to 5. A null replacement deletes one unit; equal indices at the end insert an exclamation mark.
- Three invalid ranges catch RangeError 2006. Comparing the old string checks atomic rejection. A separate edit removes just the low surrogate; charCodeAt shows the preserved high surrogate. emptyInsert inserts into null. The marker is produced by a real GraphicElement and excluded from visible text but retained in rawText.
- An invalid constructor does not lock the new format. Successful replacement locks it; the original stays locked. userData retains an object, hasOwnProperty sees fixed members, propertyIsEnumerable is false. RawText assignment and an incompatible dispatcher are rejected. Explicit null releases the retained references.
- Shape is an ordinary display object with a name and scale. GraphicElement reserves independent dimensions. Changing the reserved size does not change Shape's scale or parent. Assigning null releases the graphic reference without removing its logical marker.
- Vector.<ContentElement> starts with a null slot, accepts TextElement and GraphicElement, and rejects a plain Shape with TypeError. This specialization is preparation for groups. The last statements clear dispatcher/style references; GC handles the remaining state.

## 3. APIs and ownership

| API | Purpose |
| --- | --- |
| ContentElement | Base type, properties and GRAPHIC_ELEMENT marker; no direct construction. |
| TextElement, replaceText | Counted UTF-16 edits, NUL and surrogate units; nonblocking. |
| GraphicElement | Retains a display object and reserves space without changing the scene. |
| ElementFormat.locked | Inspect locking after the style is adopted by a leaf. |
| Vector.<ContentElement> | Typed retention of both leaf kinds. |
| [fvm_fte_replace_text](../../../src/avm2/content_text.cpp#L59) / [fvm_fte_visible_text](../../../src/avm2/content_text.cpp#L136) | Internal C90 functions in the [header](../../../src/avm2/content_text.h), owner thread, rooted arguments, output on success. |

Both ASC modes and both FlashVM engines must match the [expected trace](ContentElementMovie.trace.txt). CTest checks the [native functions](../../../tests/avm2_content_text.c) separately. The [GC fixture](../../../tests/fixtures/avm2/swf10_content_element_gc/ContentElementGCMovie.as) drops local roots and inspects managed edges on the second tick:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-text/flashvm_tests_avm2_timeline \
  --ruffle ruffle-asc --swf-version 10 --ticks 2 flashVM/tests/fixtures/avm2/swf10_content_element_gc/ContentElementGCMovie.as
```

Static dependencies in SWF 9 must be rejected. [Groups](../swf10_group_element/README.md) and [font metrics](../swf10_font_metrics/README.md) are available in separate tutorials. [TextBlock ownership and settings](../swf10_text_block/README.md) are available; visual layout and line events remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fte_replace_text` | function | [src/avm2/content_text.cpp:59](../../../src/avm2/content_text.cpp#L59) |
| `fvm_fte_visible_text` | function | [src/avm2/content_text.cpp:136](../../../src/avm2/content_text.cpp#L136) |
<!-- source-links:end -->
