# fvm_stage3d_configure_standard_reference

[English](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md) · [Standard / AGAL2](GRAPHICS_AGAL2.ru.md#guest-standard-02828)

```c
#include "flashvm/stage3d.h"
FVM_Result fvm_stage3d_configure_standard_reference(FVM_Context *context, unsigned long byte_limit);
```

Задаёт бюджет для будущих прямых запросов Standard в данном контексте VM. Вызывается владельцем вне исполнения гостя и callback. Аргумент `context` обязателен, ссылка остаётся у вызывающего. `byte_limit` равен нулю для отключения (по умолчанию) либо задаёт 96–256 МиБ в байтах на устройство в пределах лимита памяти VM. При успехе возвращается [`FVM_OK`](../include/flashvm/flashvm.h#L44), при неверном контексте, повторном входе или бюджете возвращается [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) с сохранением прежней политики.

Настройка независима от baselineExtended. Бюджет проверяется при обслуживании запроса. Для того же профиля и бюджета повторно используется живой контекст. Смена бюджета сама по себе не изменяет устройства. После потери контекста автоматический запрос учитывает текущую политику. При отключении прямой запрос даёт асинхронную ошибку, существующий контекст сохраняется. Аппаратное согласование на CPU недоступно.

[Stage3D](AVM2_STAGE3D_PROFILE_MATCHING.ru.md) · [ABC](../tests/avm2_stage3d_standard.cpp) · [C++](../src/capi/stage3d_c.cpp)

0.2829 · [RGBA_HALF_FLOAT](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md#half) · [AGAL2](GRAPHICS_AGAL2.ru.md#guest-half-02829)

0.2831 · [Context3D.setRenderToTexture · MRT](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md#mrt)

[FP16 Standard Constrained](SWF27_SUBSET.ru.md#limited) использует общий бюджет Standard с отдельным профилем одного выхода. По ссылке приведены пределы регистров и текстур.

<a id="standard-gles-02962"></a>
## v0.2962 — Диагностический GLES в Standard

При включённом [бюджете Standard](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md) хост может задать ALLOW_SOFTWARE_GL для будущего запроса гостя AUTO либо переключить существующий слой. SOFTWARE гостя по-прежнему принудительно выбирает CPU; обычный AUTO и аппаратное согласование Standard не изменены. Разреженный RGBA8 MRT проходит через драйвер (точные цвета), смешанные half-цели используют CPU. [Гостевая регрессия](../tests/avm2_stage3d_standard_gles.inc) проверяет оба движка, оба порядка доменов, очередь, переключение с сохранением текстур и потерю контекста. Физические GPU и аппаратное согласование остаются открыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:97](../include/flashvm/stage3d.h#L97) |
<!-- source-links:end -->
