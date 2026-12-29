# fvm_graphics_program_upload_options

[Русский](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.ru.md) · [AGAL wrap](AVM2_STAGE3D_WRAP.md)

```c
FVM_Result fvm_graphics_program_upload_options(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes, unsigned int flags);
```

Flags are 0 or [FVM_GRAPHICS_PROGRAM_FP13_WRAP](../include/flashvm/graphics_program.h#L77) (1). Existing AGAL1 validation, varying linking and transactional publication remain unchanged. Admits 2D wrap nibbles 2 and 3 only; no cube/rectangle repeat (AGAL2 needs a separate flag). Failure retains the accepted program pair.

[Source / Исходник](../src/capi/graphics_program.c) · [C90 test / Тест](../tests/graphics_program_wrap.c).

Since v0.2780 also [FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE](../include/flashvm/graphics_program.h#L80) (2), for the ignoresampler bit; flags may combine to 3. [Sampler bank](GRAPHICS_PROGRAM_SAMPLER_STATE.md).

0.2796: [`FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET`](../include/flashvm/graphics_program.h#L87) (4). [Native AGAL2 admission](GRAPHICS_AGAL2.md) — Explicit native API flag, 26 temporaries, CPU and GLSL/ESSL; 162 version/index cases, 52 uninitialized-lane refusals, Mesa pixel oracle. Other limits and Standard unchanged.

0.2802: AGAL2 permits 1024 records per stage (AGAL1 stays at 200). Successful upload charges exact retained arrays; insufficient budget returns OUT_OF_MEMORY and preserves the previous pair. [Details](GRAPHICS_AGAL2.md#tokens-02802).

0.2808: [non-mip TEX in structured AGAL2 flow](GRAPHICS_AGAL2.md#flow-tex-02808). Declared mip sampling in a flow stage is unsupported, and effective mip changes are rejected before execution.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET` | macro / define | [include/flashvm/graphics_program.h:87](../include/flashvm/graphics_program.h#L87) |
| `FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE` | macro / define | [include/flashvm/graphics_program.h:80](../include/flashvm/graphics_program.h#L80) |
| `FVM_GRAPHICS_PROGRAM_FP13_WRAP` | macro / define | [include/flashvm/graphics_program.h:77](../include/flashvm/graphics_program.h#L77) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:96](../include/flashvm/graphics_program.h#L96) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
