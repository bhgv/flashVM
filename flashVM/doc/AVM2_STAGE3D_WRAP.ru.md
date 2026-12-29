# AGAL1: раздельный wrap U/V (FP13 / SWF24)

В v0.2779 декодер AGAL1 с явным флагом FP13 допускает независимую адресацию
осей 2D. В AVM2 флаг определяется API **вызывающего** плана при Program3D.upload,
не версией корня или контекста. Старый SWF23 и потолок FP12 не получают допуск,
даже при заимствовании Program3D нового фильма.

| Ниббл wrap | U | V |
| --- | --- | --- |
| 0 | clamp | clamp |
| 1 | repeat | repeat |
| 2 | clamp | repeat |
| 3 | repeat | clamp |

Это расширение AGAL1, не реализация AGAL2. Нибблы 4..15, wrap cube, repeat
для RectangleTexture, конфликт параметров одного fs и прочие резервные биты
по-прежнему отклоняются. Неуспешная загрузка не меняет предыдущую программу;
неуспешная проверка выборки не меняет выход. CPU-семплер и экспорт метаданных
[`fvm_graphics_program_sampler`](../include/flashvm/graphics_program.h#L190) используют одно преобразование ниббла.
GLSL-понижение по-прежнему делегирует режим семплера хосту.

Нативный API: [fvm_graphics_program_upload_options](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.ru.md).
Старый [fvm_graphics_program_upload](../include/flashvm/graphics_program.h#L69) сохраняет базовый допуск. Гостевой API реализован в 0.2781; физический GPU-эталон открыт.

Проверки: [C90](../tests/graphics_program_wrap.c) — реальные цвета
асимметричной текстуры, обе оси, метаданные и транзакционные отказы;
[ABC](../tests/avm2_stage3d_wrap.cpp) — 24 комбинации SWF23/24, потолков,
порядка корня и интерпретатора/JIT.

Historical / Исторические источники: [FP13 release notes](https://community.adobe.com/questions-638/4-8-2014-release-flash-player-13-700183) · [AGALMiniAssembler wire flags](https://github.com/Gamua/Starling-Framework/blob/master/starling/src/com/adobe/utils/AGALMiniAssembler.as).

**0.2780:** [Нативное состояние fs](GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md) — bank, ignoresampler, общий preflight и расчёт работы; AS3 допуск ещё открыт.

**0.2781:** [Гостевое состояние fs](AVM2_CONTEXT3D_SET_SAMPLER_STATE.ru.md) — FP11.6/SWF19, три класса, метод и AGAL ignoresampler; оси FP13/SWF24, CPU-подмножество, GPU остаётся открытым.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:190](../include/flashvm/graphics_program.h#L190) |
| `fvm_graphics_program_upload` | function | [include/flashvm/graphics_program.h:69](../include/flashvm/graphics_program.h#L69) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:95](../include/flashvm/graphics_program.h#L95) |
<!-- source-links:end -->
