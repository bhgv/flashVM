# Нативное подмножество AGAL2 (R26)

[English](GRAPHICS_AGAL2.md) · [AGAL1](GRAPHICS_PROGRAM.ru.md) ·
[SWF25](SWF25_SUBSET.ru.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md)

0.2796: явный флаг [`FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET`](../include/flashvm/graphics_program.h#L85) в
[fvm_graphics_program_upload_options](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.ru.md).
Версия 2 из заголовка сохраняется в неизменяемом проверенном IR каждой
стадии. [Таблица регистров Adobe](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf#page=1152)
описывает 26 временных регистров каждой стадии AGAL2.

| Ресурс | AGAL1 | Нативное подмножество AGAL2 |
| --- | --- | --- |
| Временные регистры каждой стадии | 8 | 26 |
| Команд на стадию | 200 | 200 (нынешний предел) |
| vc / fc / varying | 128 / 28 / 8 | Без изменений |
| Цветовой выход | 1 | 1 |
| Команды шейдера | существующее подмножество AGAL1 | те же команды |

Прямые временные операнды и косвенные индексы vc проверяются по точной
версии стадии, маскам и инициализации. Общий вычислитель используется
для явного, связанного и растрового исполнения; генератор объявляет
нужный банк GLSL120/ESSL100. Публичные структуры ABI неизменны.
Фиксированный план растёт только на метаданные версии; рабочий банк
ограничен. Флаг не расширяет регистры версии 1. Стадии имеют отдельные
версии; смешанная пара допустима после проверки и связывания.
Старый upload и constrained отклоняют AGAL2; при ошибке прежняя пара
сохраняется. Неизвестные версии и новые неподдержанные команды явно
отклоняются, без понижения версии. Гостевой Program3D не выставляет флаг.

## Проверки

[Генерируемые C90 тесты](../tests/graphics_program_agal2.c) проверяют 162
комбинации стадий, версий и регистров, 52 отказа при неинициализированных
компонентах, старый upload и constrained. Пара настоящих шейдеров
AGAL2 использует vt25 как косвенный индекс матрицы vc, ft25 для tex.
CPU и независимый [эталон Mesa EGL](../tests/graphics_program_mesa.py)
для GLSL120 и ESSL100 дают RGBA (64,96,128,255).
Регрессии: AGAL1, маски, константы, семплер, wrap, constrained,
рисование (mip/RTT), render target, multisample, graphics device.

Это не поддержка Standard. Расширенные константы, varying, предел
команд, управление потоком, производные, MRT, float-текстуры, допуск
гостя и реальные GPU остаются открытыми. Приёмка R25 и отложенные
интеграции провайдеров не закрыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET` | macro / define | [include/flashvm/graphics_program.h:85](../include/flashvm/graphics_program.h#L85) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:94](../include/flashvm/graphics_program.h#L94) |
<!-- source-links:end -->
