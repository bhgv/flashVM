# Historical PBJ IF, SELECT and partial output

[Русский](README.ru.md) · [Catalog](../../README.md) · [C tutorial](../../embedding/pbj_player10/README.md)

The [source movie](ShaderControlMovie.as) independently constructs all PBJ data in ByteArray. It checks selected output initialization and the two different historical integer branch predicates. No generated ABC, SWF or PBJ files are tracked.

## Run

Build the timeline runner with the project's native-test profile; use your actual runner path and a pinned external Ruffle checkout for ASC sources and imports.

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build/workspace/vm/flashvm_tests_avm2_timeline \
  --ruffle /path/to/ruffle --swf-version 10 \
  flashVM/examples/actionscript/swf10_shader_control/ShaderControlMovie.as
```

The source runner compares optimized/unoptimized ASC with both interpreter and actual native JIT against [expected trace](ShaderControlMovie.trace.txt).

## Follow the program

- IF checks any nonzero integer; SELECT checks exactly one. Wide conditions consume the first swizzle lane.
- Repeated numeric and bitmap samples leave unwritten selected channels at zero.
- Float IF/SELECT conditions and mixed SELECT result/choice banks raise ArgumentError #2004 at ShaderData creation; replacing byteCode keeps the previous descriptor on error.
- Unwritten temporary register reads still fail plan validation and leave a prior bitmap unchanged.

| API | Role |
| --- | --- |
| [ShaderData](../../../doc/AVM2_SWF10_SHADER_DATA.md) | Copies and inspects PBJ; rejects incompatible control banks before publication. |
| [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.md) | Uses the same C numeric profile for both execution engines. |
| [fvm_pbj_validate_control_banks](../../../doc/FVM_PBJ_VALIDATE_CONTROL_BANKS.md) | Narrow early bank check. |
| [fvm_pbj_number_plan_create_profile](../../../doc/FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.md) | Explicit selected-output initialization. |

The [pinned historical conditional](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_conditional) and [bank combinations](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_select_kinds) guide the tests independently of the source movie. Full original GPU/nonfinite behavior is not claimed.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_number_plan_create_profile` | function | [include/flashvm/pbj_number_plan.h:143](../../../include/flashvm/pbj_number_plan.h#L143) |
| `fvm_pbj_validate_control_banks` | function | [include/flashvm/pbj.h:161](../../../include/flashvm/pbj.h#L161) |
<!-- source-links:end -->
