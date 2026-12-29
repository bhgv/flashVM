# SWF27 и Flash Player 16 (R28)

[English](SWF27_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF26](SWF26_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2835 — Инструменты SWF27 и предел FP16

AUTO выбирает FP16 (1600) для SWF27. Явный [`FVM_AVM2_API_FP16`](../include/flashvm/avm2_api_profile.h#L36) ограничивает
каждый вызывающий план версией его контейнера. Для SWF26 сохраняется предел FP15
даже при загрузке из SWF27. [Общая таблица](../../common/as3profile/swf_levels.inc).
ABC 46.16, теги, допуск AVM1 и бюджеты памяти прежние. SWF28+, неизвестные профили
и неподдерживаемые замены отклоняются до публикации. Каталог FP16 пока неполон.

[SWL](../../linker/swl_link_abc_movie_ex.ru.md) и [компилятор C99](../../disVM/compiler/dvm_compile_as3_project_ex.ru.md)
создают SWF9–27 FWS/CWS и SWF13–27 ZWS при включённом кодировщике.
Пример — `swl abc out.swf init.abc --swf-version 27 --zws`.
[Матрица планов](../tests/avm2_container_versions.cpp) проверяет 21 профиль ×
19 × 19 пар версий × два движка. [Тест линкера](../tests/avm2_container_linker.py)
проигрывает 53 файла с ZWS и 38 без него. [Тест компилятора](../../disVM/compiler/tests_as3_target_playback.py)
проверяет 15 версий × два режима сцены × два режима оптимизации × три формата,
независимую распаковку и некорректные замены.

<a id="limited"></a>
## v0.2837 — Standard Constrained на CPU

[Flash Player 16](https://community.adobe.com/questions-638/12-9-2014-release-flash-player-16-703502) ·
[Adobe](https://uploads-us-west-2.insided.com/adobedme-en/attachment/704345_chart.png) ·
[Context3DProfile](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DProfile.html)

Константа только для чтения `Context3DProfile.STANDARD_CONSTRAINED` и прямой
запрос требуют эффективного FP16. Для CPU задайте бюджет через
[fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md).
По умолчанию он нулевой. После включения можно вызвать

```actionscript
plane.requestContext3D("software", Context3DProfile.STANDARD_CONSTRAINED);
```

После `context3DCreate` проверьте `plane.context3D.profile`. Два профиля
Standard используют общую настройку, но разные поколения устройства.
Смена профиля завершает прежнее поколение. Повтор с тем же профилем и
бюджетом переиспользует его. После потери восстанавливается выбранный тип
с учётом текущей политики. Нулевой бюджет сохраняет старое поколение
и приводит к асинхронной ошибке. Поиск GPU не выбирает CPU.

Подмножество CPU, стороны текстур в пикселях, до 1024 команд на стадию:

| AGAL2 | standardConstrained | standard |
| --- | --- | --- |
| vc / fc | 250 / 64 | 250 / 64 |
| vt / ft | 26 / 26 | 26 / 26 |
| v / fs | 8 / 8 | 10 / 16 |
| oc | oc0 | oc0–oc3 |
| od | — | ✓ |
| if / ddx / ddy | ✓ | ✓ |
| RGBA8 2D / Rectangle | 4096 | 4096 |
| RGBA16F 2D / Cube | 2048 | 2048 |

Отклонённая пара шейдеров сохраняет программу, учёт памяти и состояние
сэмплеров. Отклоняется даже условная запись в v8. Обычная D24S8 доступна.
Бюджеты ресурсов и работы проверяются независимо. Предел 4096 относится
к несжатым байтовым текстурам 2D и Rectangle. Для half-float, кубов и
сжатых текстур действуют отдельные ограничения.

[Согласование](../tests/avm2_stage3d_matching_fp16.inc) ·
[Гостевой код](../tests/avm2_stage3d_standard_constrained.inc) ·
[Допуск программ](../src/capi/graphics_program.c).
Одни и те же программы проверяются на обоих профилях. Интерпретатор и JIT
исполняют рисование с v7, fs7, производными, ветвлением и half-float.
Программный тест Mesa не подтверждает согласование с физическим GPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP16` | enum constant | [include/flashvm/avm2_api_profile.h:36](../include/flashvm/avm2_api_profile.h#L36) |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:90](../include/flashvm/stage3d.h#L90) |
<!-- source-links:end -->
