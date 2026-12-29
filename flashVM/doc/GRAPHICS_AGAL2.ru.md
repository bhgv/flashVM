# Нативное подмножество AGAL2 (R26)

[English](GRAPHICS_AGAL2.md) · [AGAL1](GRAPHICS_PROGRAM.ru.md) ·
[SWF25](SWF25_SUBSET.ru.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md)

В 0.2796 введён явный флаг [`FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET`](../include/flashvm/graphics_program.h#L87) в
[fvm_graphics_program_upload_options](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.ru.md).
Версия 2 из заголовка сохраняется в неизменяемом проверенном IR каждой
стадии. [Таблица регистров Adobe](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf#page=1152)
описывает 26 временных регистров каждой стадии AGAL2.

| Ресурс | AGAL1 | Нативное подмножество AGAL2 в 0.2796 |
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

## fc (0.2799)

Банк AGAL2 расширен до 64 констант фрагмента (fc0…fc63), включая
маски строк матриц. AGAL1 по-прежнему допускает только fc0…fc27.
Новый [fvm_graphics_program_set_constants_options](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS_OPTIONS.ru.md)
с явным флагом AGAL2_SUBSET записывает расширенный банк без необходимости
привязки программы; прежний setter сохраняет границы. Банк вершин пока
128. Публичные записи входа/выхода не изменены: существующий массив
constants[128][4] достаточен, opaque device увеличивает банк фрагмента
на 576 байт. Потеря контекста очищает весь банк. Constrained отклоняет
расширенную запись; ошибочный диапазон или неfinite не оставляют
частичных изменений.

[Тест](../tests/graphics_program_agal2_constants.c) проверяет 130
комбинаций версии и номера, матрицу на границе, привязанное исполнение,
переключение версий, растровый вывод 4×4 и потерю контекста. Теперь
fc63 меняет выбор текселя пары из предыдущего теста; CPU, GLSL120 и
ESSL100 Mesa совпадают: RGBA (17,19,23,255), вместо (64,96,128,255).
Повторены регрессии графического устройства, AGAL1, draw, RTT,
multisample и гостевые Stage3D matching, ATF v2, sampler, rectangle, wrap.
Допуск гостевого Standard, vc250, varying10, команды/пределы AGAL2,
MRT, float-текстуры и физические GPU не завершены.


Повторная сборка поверх независимого коммита 0.2798 с регистровым JIT: 1088 исходников; тест Int32-циклов, матрица SWF9–25 и перечисленные графические проверки прошли.

## vc (0.2800)

Нативный AGAL2 допускает vc0…vc249, AGAL1 ровно vc0…vc127.
Старый публичный массив constants[128][4] не изменён; при прямом или
косвенном обращении за его пределы старый run возвращает INVALID_ARGUMENT
и сохраняет выход. Новый [fvm_graphics_program_run_extended](FVM_GRAPHICS_PROGRAM_RUN_EXTENDED.ru.md)
совместно с [FVM_GraphicsShaderConstantBank](../include/flashvm/graphics_program.h#L129) предоставляет 250 float4;
предел фактической версии стадии проверяется независимо от размера массива.
Матрица на vc246 допустима, на vc247 с четырьмя строками нет. Косвенный
индекс округляется к нулю, смещение и строка прибавляются до проверки.
GLSL/ESSL объявляет только используемые прямые константы либо банк из
128/250 vec4 для косвенного обращения.

Setter с AGAL2_SUBSET расширяет банк устройства до 250 vc, старый
setter ограничен 128. Привязанное исполнение и индексированный CPU
draw используют полный банк без переполнения старых записей.
Привязка/перезагрузка не стирают банк, потеря контекста очищает.
Непрозрачное устройство увеличилось ещё на 1952 байта.

[Тест](../tests/graphics_program_agal2_vertex_constants.c): 502 прямых
комбинации, 248 косвенных, размеры записи, откат, строки матрицы,
4×4 RGBA, потеря контекста. В тесте Mesa высокая vc245 содержит индекс
246 четырёх строк vc246…249; CPU, GLSL120/ESSL100 дали прежний RGBA
(17,19,23,255). Повторены графические и гостевые регрессии, тест
регистрового JIT. Остались varying10, команды/пределы AGAL2, MRT,
float-текстуры, гостевой Standard, реальные GPU и R25.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET` | macro / define | [include/flashvm/graphics_program.h:87](../include/flashvm/graphics_program.h#L87) |
| `fvm_graphics_program_run_extended` | function | [include/flashvm/graphics_program.h:142](../include/flashvm/graphics_program.h#L142) |
| `fvm_graphics_program_set_constants_options` | function | [include/flashvm/graphics_program.h:190](../include/flashvm/graphics_program.h#L190) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:96](../include/flashvm/graphics_program.h#L96) |
| `FVM_GraphicsShaderConstantBank` | struct | [include/flashvm/graphics_program.h:129](../include/flashvm/graphics_program.h#L129) |
<!-- source-links:end -->
