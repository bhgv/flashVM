# Finite textured PBJ plan and grid

[Русский](PBJ_SAMPLE_PLAN.ru.md) · [Float plan](PBJ_FLOAT_PLAN.md) · [Grid](PBJ_GRID.md) · [Tutorial](../examples/embedding/pbj_sample_plan/README.md)

The extension uses the original verified immutable plan and private register scratch; there is no second evaluator. [pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h) exposes four additions:

- [fvm_pbj_float_plan_create_sampled](FVM_PBJ_FLOAT_PLAN_CREATE_SAMPLED.md): allow version-1 texture declarations and sampleNearest/sampleLinear with two initialized float coordinates and the declared output channel count or full RGBA destination with zero padding.
- [fvm_pbj_float_texture_channels](FVM_PBJ_FLOAT_TEXTURE_CHANNELS.md): inspect texture channel count by wire index, independent of source lifetime.
- [fvm_pbj_float_plan_run_sampled](FVM_PBJ_FLOAT_PLAN_RUN_SAMPLED.md): evaluate one sample with a host sampling callback returning finite float cells.
- [fvm_pbj_float_grid_run_sampled](FVM_PBJ_FLOAT_GRID_RUN_SAMPLED.md): execute the same plan over a row-major grid, with separate sampling and work-poll state.

The texture-free create/run/grid calls retain their prior admission rules. The sampling callback can use [fvm_pbj_texture_sample](FVM_PBJ_TEXTURE_SAMPLE.md) for a finite packed float view. The C helper uses nearest/four-tap linear filtering and explicit clamp or zero-outside-center policies. [Texture guide](PBJ_TEXTURE.md).

See [synchronous ShaderJob texture inputs](AVM2_SWF10_SHADER_JOB.md). Structured branches skip sampling calls in unselected arms; [regression](../tests/pbj_flow.c) checks no host callback and rollback on a failing selected sample. Finite matrix inputs and products use the [same plan](PBJ_FLOAT_PLAN.md). [BitmapData.applyFilter](AVM2_SWF10_SHADER_FILTER.md) uses the sampled extension; display-list filters/fills, GPU, public integer uniforms, unlisted integer/logical opcodes and historical texture-edge/alpha/rounding compatibility remain open. See [source-built tests](../tests/pbj_sample_plan.c) and [texture tests](../tests/pbj_texture.c).

Wire sample layout and differing border policies were checked against the pinned Ruffle [parser](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/render/pixel_bender/src/parser.rs) and [renderer notes](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/render/wgpu/src/pixel_bender.rs); the implementation is native FlashVM C90.

The sampled plan shares the [last output rule](FVM_PBJ_LAST_OUTPUT.md) and input qualifier interpretation with the unsampled plan. A full RGBA destination is also admitted for a 1–3 channel texture. The callback still receives the declared channel count; the plan supplies deterministic zero padding. Arbitrary differing partial masks remain unsupported. Padding values are a finite CPU rule, not historical GPU parity. The independently supplied historical float2/3/4 division programs match both rows of their expected numeric output. The original float1 program divides additional unused lanes by zero, and this finite profile still rejects it. A source-authored scalar-broadcast variant succeeds for every arity. See [texture tutorial](../examples/actionscript/swf10_shader_texture/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_grid_run_sampled` | function | [include/flashvm/pbj_sample_plan.h:56](../include/flashvm/pbj_sample_plan.h#L56) |
| `fvm_pbj_float_plan_create_sampled` | function | [include/flashvm/pbj_sample_plan.h:35](../include/flashvm/pbj_sample_plan.h#L35) |
| `fvm_pbj_float_plan_run_sampled` | function | [include/flashvm/pbj_sample_plan.h:49](../include/flashvm/pbj_sample_plan.h#L49) |
| `fvm_pbj_float_texture_channels` | function | [include/flashvm/pbj_sample_plan.h:41](../include/flashvm/pbj_sample_plan.h#L41) |
| `fvm_pbj_texture_sample` | function | [include/flashvm/pbj_texture.h:54](../include/flashvm/pbj_texture.h#L54) |
<!-- source-links:end -->
