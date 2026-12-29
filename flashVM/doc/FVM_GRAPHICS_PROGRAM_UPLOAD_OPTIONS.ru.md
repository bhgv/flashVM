# fvm_graphics_program_upload_options

[English](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.md) · [AGAL wrap](AVM2_STAGE3D_WRAP.ru.md)

```c
FVM_Result fvm_graphics_program_upload_options(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes, unsigned int flags);
```

Явные flags: 0 либо [FVM_GRAPHICS_PROGRAM_FP13_WRAP](../include/flashvm/graphics_program.h#L77) (1). Остальная проверка AGAL1, связка varying и транзакционная публикация прежние. Разрешает только нибблы wrap 2 и 3 2D, не разрешает cube/rectangle repeat, AGAL2 без отдельного флага. Ошибка не меняет принятую пару.

[Source / Исходник](../src/capi/graphics_program.c) · [C90 test / Тест](../tests/graphics_program_wrap.c).

Дополнительно с v0.2780: [FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE](../include/flashvm/graphics_program.h#L80) (2), бит ignoresampler; комбинация 3 допустима. [Sampler bank](GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md).

0.2796: [`FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET`](../include/flashvm/graphics_program.h#L87) (4). [Нативный допуск AGAL2](GRAPHICS_AGAL2.ru.md) — Явный флаг нативного API, 26 временных регистров, CPU и GLSL/ESSL; 162 проверки версии/номера, 52 отказа чтения неинициализированных компонент, Mesa пиксельный эталон. Остальные лимиты и Standard не изменены.

0.2802: AGAL2 допускает 1024 команды на стадию (AGAL1 — 200). Успешная загрузка учитывает точный объём массивов; нехватка бюджета даёт OUT_OF_MEMORY с сохранением прежней пары. [Подробнее](GRAPHICS_AGAL2.ru.md#tokens-02802).

0.2808: [TEX без mip в структурных ветвлениях AGAL2](GRAPHICS_AGAL2.ru.md#flow-tex-02808). Объявленный mip в стадии с ветвлением не поддерживается, эффективный mip отклоняется до исполнения.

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
