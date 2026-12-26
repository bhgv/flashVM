# Check a multilingual caption with an embedded font

[Русский](README.ru.md) · [AS3 source](Font4Movie.as) · [API](../../../doc/AVM2_SWF10_FONT4.md) · [Host C API](../../../doc/FVM_SWF_FONT4_OPEN.md)

## Build from the repository root

Use a C/C++ toolchain, CMake, Ninja, Python 3, Git and Java. If the pinned Ruffle checkout already exists, skip the first three commands. The [packer](../../../tests/fixtures/avm2/font4/run.py) uses its ASC compiler and declarations. Install Python fontTools: the [CFF recipe](../../../tests/fixtures/avm2/font4/build_face.py) constructs original outlines during AS3 packaging and C test builds. No compiled font or header is tracked. The generated C include lives at build-text/generated-fonts/fixtures/avm2/font4/face.inc.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_swf_font4
ctest --test-dir build-text --output-on-failure --no-tests=error -R '^flashvm_tests_swf_font4$'
python3 flashVM/tests/fixtures/avm2/font4/run.py --ruffle ruffle-asc \
  --runner build-text/flashvm_tests_avm2_timeline --output build-text/Font4Movie.swf
```

## Read the result

1. The packer places a DefineFont4 before the document class and binds ID 42 to `ShapesFont`. Compiling the AS3 alone leaves out the font. The saved file is the unoptimized FWS variant. This example writes a trace and has no visible text field.
2. Before registration call [FontDescription.isFontCompatible](../../../doc/AVM2_SWF10_FONT_DESCRIPTION.md). Expect `local true`. Instantiate the linked class and call `Font.registerFont` twice. `Font.enumerateFonts(false)` returns one face. Read the constant through the class and check its ownership and enumerability.
3. In `styles`, only the bold italic `fvm shapes` request matches. Keep the face in a member. On the second EXIT_FRAME after collection, check **AБ**, **Z**, U+1F7E5 and the empty string. The custom font maps Б and the supplementary character to the same box. Z is deliberately absent.
4. Compare the [expected trace](Font4Movie.trace.txt). The runner checks both ASC modes, FWS and CWS, the interpreter and native JIT. A separate [SWF 9 movie](../../../tests/fixtures/avm2/font4/Font4GateMovie.as) checks error 1069.

```text
linked FVM Shapes true
faces 1 embeddedCFF
constant true true false
FVM Shapes boldItalic embeddedCFF
coverage true false true true
```

Try replacing Б with Z. The first coverage result becomes false and the reference comparison should fail. Restore the string before running the suite. If opening the face returns [`FVM_UNSUPPORTED`](../../../include/flashvm/flashvm.h#L48), check the font profile. For drawing, follow the [C test](../../../tests/swf_font4.c) from font to [layout and path](../../../doc/TEXT_LAYOUT.md).

The movie now also checks the design metric snapshot, scaled size and independent Rectangles; see the [FontMetrics tutorial](../swf10_font_metrics/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../../../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
