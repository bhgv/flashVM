# Finite float texture views

[Русский](PBJ_TEXTURE.ru.md) · [Sampled plan](PBJ_SAMPLE_PLAN.md) · [C API](FVM_PBJ_TEXTURE_SAMPLE.md)

A [FVM_PbjTextureView](../include/flashvm/pbj_texture.h#L29) borrows tightly packed row-major finite float cells with 1–4 channels. Dimensions are positive and limited to 2^23 for the half-pixel float convention; cell_count must exactly equal width × height × channels. No image-file decoder, VM, rendering backend or allocation is involved.

Coordinates use pixel units, with the first center at (0.5, 0.5). Nearest selects floor, linear interpolates four adjacent centers. CLAMP extends edge pixels; ZERO returns zero when the center falls outside the rectangle and clamps contributing taps for an interior center. Both policies are explicit because ShaderJob and ShaderFilter can differ. This is a finite portable profile, not a proof of historical GPU precision. Nonfinite coordinates or contributing cells are rejected, preserving result.

See [implementation](../src/capi/pbj_texture.c), [tests](../tests/pbj_texture.c), [tutorial](../examples/embedding/pbj_sample_plan/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_PbjTextureView` | struct | [include/flashvm/pbj_texture.h:29](../include/flashvm/pbj_texture.h#L29) |
<!-- source-links:end -->
