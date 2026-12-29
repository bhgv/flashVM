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

## flow (0.2801)

Нативные стадии версии 2 принимают структурные скалярные условия
`ife`, `ine`, `ifg` (не меньше), `ifl` (строго меньше), необязательный
`els` и обязательный `eif`. Коды соответствуют
[таблице AGAL2](https://webarchive-beta.loc.gov/playback-services/general/20240224010919mp_/https://www.adobe.com/devnet/flashplayer/articles/what-is-agal.html)
и [ассемблеру версии 2](https://github.com/Gamua/Starling-Framework/blob/master/starling/src/com/adobe/utils/AGALMiniAssembler.as).
Оба операнда сравнения требуют повторённую скалярную компоненту
(xxxx, yyyy, zzzz, wwww); резервные поля назначения и маркеров нулевые.
[Декодер](../src/capi/agal_decode.c) и
[проверка путей](../src/capi/agal_flow_decode.c) вычисляют цели переходов
вперёд и пересекают маски гарантированно записанных временных регистров,
varying и выходов на слияниях. Используемые входы учитываются во всех
ветвях; запись varying только в одной ветви допускает объявление,
но не удовлетворяет чтению фрагмента. Незакрытые/дублированные маркеры,
неверные операнды и неполные записи отклоняют загрузку транзакционно.

Локальный стек проверки вмещает 16 вложенных условий; это бюджет
реализации FlashVM, а не утверждение об историческом аппаратном пределе.
Сохраняется предел 200 команд. CPU исполняет только выбранную ветвь,
отклоняет неконечные значения условий и не публикует выход при ошибке
исполняемой арифметики. GLSL120/ESSL100 формируют обычные if/else.
Смешивание tex и ветвлений в одной стадии остаётся UNSUPPORTED:
расхождение соседей при выборке и implicit LOD ещё не реализовано.
Выборка в другой стадии разрешена. Публичный ABI не изменён,
гостевой Standard не допускается, производные и новые провайдеры
не заявляются.

[Регрессия](../tests/graphics_program_agal2_flow.c): четыре сравнения
с меньше/равно/больше в обеих стадиях (24 случая), swizzle не x,
вложенность, пропуск неверной арифметики, откат при активной ошибке,
маски путей, связывание, неверные записи, вложенность 16/17 и точные
пиксели 4x4 при расхождении фрагментов. [Mesa](../tests/graphics_program_mesa.py)
совпадает с CPU для обеих ветвей вершины (RGBA 17,19,23,255 /
64,96,128,255) и всех 16 красно-зелёных пикселей в GLSL120/ESSL100.
Перепроверены AGAL1/2, семплеры, draw, RTT, multisample, device и
ограниченные профили. Открыты: 10 varying, бюджет команд, производные,
tex/ветвления, MRT/float-текстуры, гостевой Standard/провайдеры,
физические GPU и приёмка R25.

## tokens (0.2802)

[Таблица AGAL](https://airsdk.dev/docs/development/appendixes/adobe-graphics-assembly-language-agal/agal-bytecode-format)
задаёт 200 команд AGAL1 и 1024 команды AGAL2 на стадию.
[Проверка количества](../src/capi/agal_decode.c) теперь отдельно
допускает 1…200 (не более 4807 байт) и 1…1024 (не более 24583 байт).
Прежний [FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES](../include/flashvm/graphics_program.h#L14) остаётся 4807;
[FVM_GRAPHICS_AGAL2_MAX_SHADER_BYTES](../include/flashvm/graphics_program.h#L21)
отражает расширенный предел для явного нативного подмножества.
Заголовок 7 байт и запись 24 байта без изменений. Неверная стадия,
хвост, пустой диапазон и превышение отклоняются до выделения.
Гостевой вход ByteArray по-прежнему допускает только AGAL1.

[Хранилище программы](../src/capi/graphics_program.c) — одно выделение:
заголовок и два массива декодированных команд точной длины. Создание
учитывает заголовок; загрузка при успехе учитывает реальный объём
пары, не резервирует 200/1024 записей на стадию. Замена проверяет
общий бюджет байтов устройства за вычетом прежней пары и выделяет
ограниченную временную память без публикации. При отказе выделения,
бюджета либо связывания прежние код, токен, привязка и used_bytes
не меняются. Уменьшение пары, dispose и потеря возвращают удерживаемые
байты. Как раньше, логический бюджет не учитывает метаданные аллокатора
и временную замену. Это меняет отчёт об удерживаемой памяти AGAL1,
но не формат и не ABI публичных записей.

[Регрессия](../tests/graphics_program_agal2_budget.c): 32 границы
версий/стадий (0,1,199,200,201,1023,1024,1025), результат максимальной
последовательности, переход через 1024 записи за диапазон 8 бит,
размер выдачи GLSL, две полные стадии при точном бюджете и на байт
меньше, соседний обычный буфер, сохранение привязки, уменьшение и
потеря контекста. Эталонный draw сохраняет текущие пределы треугольников,
проб и чтений; отдельный пересмотр учёта ALU-работы CPU для длинных
шейдеров открыт. Прежние короткие шейдеры успешно сверены с Mesa;
не заявляется компиляция каждой 1024-командной программы на любом GPU.
Открыты varying10, производные, tex/ветвления, MRT/float-текстуры,
Standard/провайдеры и приёмка R25.

Изменённые C-модули и оба новых теста также прошли ASan/UBSan; LeakSanitizer в трассируемой среде хоста недоступен.

## varyings (0.2804)

[Таблица AGAL](https://airsdk.dev/docs/development/appendixes/adobe-graphics-assembly-language-agal/agal-bytecode-format)
задаёт восемь строк varying для AGAL1 и десять для AGAL2. Проверка
учитывает версию каждой стадии отдельно. Маски чтения фрагмента должны
покрываться гарантированными записями вершины, включая все ветви.
Условная запись допускает объявление varying, но не удовлетворяет
безусловному чтению фрагмента.

Прежние [FVM_GraphicsShaderInputs](../include/flashvm/graphics_program.h#L34) и [FVM_GraphicsShaderOutputs](../include/flashvm/graphics_program.h#L45), как и
макрос восьми строк, не изменены. Дополнительный
[graphics_program2.h](../include/flashvm/graphics_program2.h) содержит
[FVM_GRAPHICS_AGAL2_VARYINGS](../include/flashvm/graphics_program2.h#L15), [FVM_GraphicsShaderInputs2](../include/flashvm/graphics_program2.h#L20) (250 констант,
8 атрибутов, 10 varying) и [FVM_GraphicsShaderOutputs2](../include/flashvm/graphics_program2.h#L31) (10 varying на
выходе). Используйте [явный run2](FVM_GRAPHICS_PROGRAM_RUN2.ru.md),
[привязанный run2](FVM_GRAPHICS_PROGRAM_RUN_BOUND2.ru.md) либо
[привязанный vertex2](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX2.ru.md).
Старые вызовы при возможном чтении или записи v8/v9 возвращают
INVALID_ARGUMENT до исполнения или чтения геометрии, не обрезают
результат и не подставляют отсутствующие входы. План версии 1 сохраняет
старые пределы и с новыми записями. Конечны только выбранные компоненты.

Общий исполнитель заимствует представления банков без копирования
полных входов; проба растра содержит лишь десять varying, константы
заимствуются у устройства. Полные выходы проходят однородное отсечение
и перспективную интерполяцию; старые записи не переинтерпретируются.
GLSL/ESSL объявляют реально используемые v8/v9. Это не подтверждает
возможности физических GPU и не допускает профиль Standard.

[Регрессия](../tests/graphics_program_agal2_varyings.c): 44 пары
независимых версий, границы 0…10, частичные маски, условные записи,
отказ перезагрузки, отказ старых явного/привязанного/вершинного вызовов,
полные вызовы и откат при неверном размере. Большой треугольник
отсекается и рисуется с обеими высокими строками; 16 красно-зелёных
пикселей совпадают с независимой Mesa GLSL120/ESSL100. Перепроверены 14
прежних программ графики и восемь гостевых/JIT, включая независимый
0.2803 Number/integer register loop. Открыты производные AGAL2, 16
семплеров, выход глубины, tex/ветвления, float-ресурсы и actual Standard.

<a id="samplers-02806"></a>
## 0.2806 — полные 16 слотов семплеров фрагмента

AGAL1 ограничивает fs диапазоном 0..7. С явным флагом допуска AGAL2
и фрагментом версии 2 принимаются fs0..fs15; выборка на вершинной стадии
не поддерживается. Банк устройства и декодированное состояние каждой
стадии содержат 16 слотов. Старый API сохраняет 0..7; нативные вызовы
используют дополнительные функции ниже. AGAL1 отклоняет fs8 даже с
вершиной AGAL2; запрос высокого fs у фрагмента AGAL1 также недопустим.

CPU preflight, выборка, неявный LOD, учёт чтений помощников,
декларации GLSL/ESSL и проверка feedback цели используют расширенный банк.
Привязка/перезагрузка публикует статику кроме ignoresampler. Удаление
текстуры очищает все её слабые слоты; потеря контекста очищает привязки
и сбрасывает эффективное состояние. Constrained отклоняет высокие слоты.
Гостевой предел, размер публичных записей, ABI провайдера и возможности
Standard не изменены.

[fvm_graphics_texture_bind2](FVM_GRAPHICS_TEXTURE_BIND2.ru.md) · [fvm_graphics_texture_get_bound2](FVM_GRAPHICS_TEXTURE_GET_BOUND2.ru.md) · [fvm_graphics_program_sampler2](FVM_GRAPHICS_PROGRAM_SAMPLER2.ru.md) · [fvm_graphics_program_sampler_encoding2](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING2.ru.md) · [fvm_graphics_program_set_sampler_state2](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE2.ru.md) · [fvm_graphics_program_get_sampler_state2](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE2.ru.md)

[Регрессия](../tests/graphics_program_agal2_samplers.c): 34 независимые
пары версии/индекса, неверный старший байт, конфликт состояния,
отрицательные запросы старого API/метаданных, 16 разных текселей,
индексный draw всех слотов, перезагрузка и ignoresampler, неверное
состояние, несовпадение cube, учёт чтений, dispose, реальный feedback
цели и restore. Mesa GLSL120 и ESSL100 независимо связали все 16
активных uniform; RGBA (136,136,16,255) совпадает с CPU во всех 16 пикселях.
Физическая GPU-ёмкость не проверена. Открыты производные, выход глубины,
tex/ветвления, бюджет ALU draw, float-ресурсы и гостевой Standard.

<a id="draw-work-02807"></a>
## 0.2807 — ограничение работы CPU-шейдеров

Нативная пара с хотя бы одной стадией AGAL2 использует отдельный общий
предел [`FVM_GRAPHICS_DRAW_MAX_AGAL2_STEPS`](../include/flashvm/graphics_draw.h#L18) (= 16 777 216 посещений команд)
на индексный эталонный draw. Это консервативный бюджет реализации, а не
предел формата AGAL. Одна единица на декодированный token каждого
выполненного вызова вершины/фрагмента; статически учитываются обе ветви.
Mip-помощники учитываются по полному числу команд каждой соседней пробы;
чтения текселей ограничены отдельно. Повторные индексы учитываются снова,
поскольку кэш вызовов не предполагается.

Проверка — до получения/исполнения вершин и до исполнения фрагмента,
в том числе до изменения depth/stencil или последующего discard.
При UNSUPPORTED (предел) либо отказе callback цвет, depth/stencil,
хранимые многовыборочные данные и публикация текстур остаются неизменными.
Counted API добавляет тот же учёт к треугольникам, пробам прямоугольника,
копиям, чтениям и resolve; ранее учтённые команды mip-помощников не
дублируются. У чистых пар AGAL1 прежний callback и пределы без изменений.
Явные единичные вызовы, гостевой допуск и ABI GPU не изменены.

[Регрессия](../tests/graphics_program_agal2_draw_work.c): независимые версии,
ровно 128 единиц для 4x4 и пяти команд фрагмента, обе ветви, 192 единицы
с mip-помощниками, откат при нехватке одной единицы, RTT и MSAA, арифметика
точного предела, реальный draw 128x128 из 1024 команд с превышением на
12 посещений (без callback), неизменная цель при позднем отказе,
успешный draw со scissor. Будущий GPU-бэкенд определит свой бюджет отдельно.
Открыты производные, выход глубины, tex/ветвления, float-ресурсы и actual Standard.

<a id="flow-tex-02808"></a>
## 0.2808 — TEX без mip внутри структурных ветвлений

Нативное подмножество AGAL2 допускает выборку перед, внутри и после
скалярных if/else фрагмента, если все объявленные семплеры используют
mip=none. Выборка нулевого уровня не требует производной координат
между соседями. Каждый вызов идёт своим путём; невыбранный путь не
вычисляет арифметику и координаты TEX. Проверка гарантированных записей
и конфликтов семплеров продолжает учитывать оба пути. Все статически
используемые текстуры должны быть привязаны и совместимы даже в
невыбранной ветви; feedback запрещён по всем таким слотам.

Объявленный mip, отличный от none, отклоняется при upload в обоих
порядках команд (даже ignoresampler). При исполнении и preflight draw
переопределение привязанного семплера либо ignoresampler с nearest/linear
mip даёт UNSUPPORTED до вычисления шейдера и публикации выхода.
Непривязанная обычная программа использует объявленное состояние.
Консервативный бюджет учитывает чтения обеих ветвей без соседей.
GLSL/ESSL выдают реальные ветвления и выборки; потребитель обязан задать
фильтрацию без mip и одинаковые min/mag фильтры. Не объявляется физический
GPU/провайдер или гостевой Standard. Расходящиеся mip-ветви и явные
ddx/ddy требуют вычисления расходящихся соседей; они открыты, как и
выход глубины, float-ресурсы и приёмка R25.

[Регрессия](../tests/graphics_program_agal2_flow_texture.c): обе ветви
пишут temp, отказ неполной компоненты, высокие fs8/fs15 и v8, неверный
объявленный mip в обоих порядках (прежний тест flow), overrides и ignore,
отсутствующий слот невыбранной ветви, отказ динамического mip с сохранением
выхода и цели, полный индексный draw. Mesa GLSL120/ESSL100 независимо
дали точное красно-зелёное разделение всех 16 пикселей.

## Выровненные экранные производные (v0.2810)

<a id="derivatives-02810"></a>

Нативные команды фрагментов AGAL2 26 (ddx) и 27 (ddy) допускают один
операнд, обычный swizzle и маски назначения. AGAL1 и вершинные
производные пока не поддерживаются. CPU исполняет полный квадрат 2x2,
выровненный по чётным x и y от нижней границы цели. Соседи получают
перспективную интерполяцию того же отсечённого треугольника, в том числе
вне покрытия/scissor; ddx — правый минус левый, ddy — верхний минус
нижний. Все источники снимаются до записи, включая совпадающие
регистры и маски. Ошибка интерполяции или вычисления соседа откатывает
весь draw.

Допускаются линейные программы с одной пробой (backbuffer или RTT);
TEX, KIL, ветвления и MSAA в сочетании с производными пока не
поддерживаются. Отдельные вызовы без растра возвращают UNSUPPORTED
без записи результата. Учёт draw взимает четыре визита команд на
покрытую пробу. GLSL120 выдаёт dFdx/dFdy, ESSL100 требует
GL_OES_standard_derivatives. Потребитель должен обеспечить расширение
и соблюдать ограничения; производные высших порядков не переносимы
на GPU. Не заявляется допуск Standard гостя, физического GPU,
производных в расходящихся ветвях, float/MRT.

[Регрессия](../tests/graphics_program_agal2_derivatives.c): версии,
стадии, поля, сохранение пары/выхода, нелинейные высокие varying и все
16 пикселей, точный бюджет и откат MSAA. Независимая Mesa GLSL120/ESSL100
получила те же 16 цветов.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_AGAL2_MAX_SHADER_BYTES` | macro / define | [include/flashvm/graphics_program.h:21](../include/flashvm/graphics_program.h#L21) |
| `FVM_GRAPHICS_AGAL2_VARYINGS` | macro / define | [include/flashvm/graphics_program2.h:15](../include/flashvm/graphics_program2.h#L15) |
| `FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES` | macro / define | [include/flashvm/graphics_program.h:14](../include/flashvm/graphics_program.h#L14) |
| `FVM_GRAPHICS_DRAW_MAX_AGAL2_STEPS` | macro / define | [include/flashvm/graphics_draw.h:18](../include/flashvm/graphics_draw.h#L18) |
| `FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET` | macro / define | [include/flashvm/graphics_program.h:87](../include/flashvm/graphics_program.h#L87) |
| `fvm_graphics_program_get_sampler_state2` | function | [include/flashvm/graphics_program2.h:112](../include/flashvm/graphics_program2.h#L112) |
| `fvm_graphics_program_run_extended` | function | [include/flashvm/graphics_program.h:142](../include/flashvm/graphics_program.h#L142) |
| `fvm_graphics_program_sampler2` | function | [include/flashvm/graphics_program2.h:87](../include/flashvm/graphics_program2.h#L87) |
| `fvm_graphics_program_sampler_encoding2` | function | [include/flashvm/graphics_program2.h:94](../include/flashvm/graphics_program2.h#L94) |
| `fvm_graphics_program_set_constants_options` | function | [include/flashvm/graphics_program.h:190](../include/flashvm/graphics_program.h#L190) |
| `fvm_graphics_program_set_sampler_state2` | function | [include/flashvm/graphics_program2.h:104](../include/flashvm/graphics_program2.h#L104) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:96](../include/flashvm/graphics_program.h#L96) |
| `fvm_graphics_texture_bind2` | function | [include/flashvm/graphics_program2.h:73](../include/flashvm/graphics_program2.h#L73) |
| `fvm_graphics_texture_get_bound2` | function | [include/flashvm/graphics_program2.h:79](../include/flashvm/graphics_program2.h#L79) |
| `FVM_GraphicsShaderConstantBank` | struct | [include/flashvm/graphics_program.h:129](../include/flashvm/graphics_program.h#L129) |
| `FVM_GraphicsShaderInputs` | struct | [include/flashvm/graphics_program.h:34](../include/flashvm/graphics_program.h#L34) |
| `FVM_GraphicsShaderInputs2` | struct | [include/flashvm/graphics_program2.h:20](../include/flashvm/graphics_program2.h#L20) |
| `FVM_GraphicsShaderOutputs` | struct | [include/flashvm/graphics_program.h:45](../include/flashvm/graphics_program.h#L45) |
| `FVM_GraphicsShaderOutputs2` | struct | [include/flashvm/graphics_program2.h:31](../include/flashvm/graphics_program2.h#L31) |
<!-- source-links:end -->
