# Точные числовые входы PBJ

[English](PBJ_NUMBER_PLAN.md) · [Float-план](PBJ_FLOAT_PLAN.ru.md) · [ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md)

[Заголовок C90](../include/flashvm/pbj_number_plan.h) расширяет прежний неизменяемый план. Нет второго декодера, исполнителя или JIT-реализации.

- [fvm_pbj_number_plan_create](FVM_PBJ_NUMBER_PLAN_CREATE.ru.md): разрешает float, матрицы и int/bool 1–4 как входы; текстуры только при sampled != 0. Для int/bool нужен бит банка 0x8000 и соответствующая маска каналов. Объявления не пересекаются внутри банка; один индекс допустим в разных банках. Выход остаётся float-вектором.
- [fvm_pbj_number_plan_run](FVM_PBJ_NUMBER_PLAN_RUN.ru.md): double точно хранит signed32. Неконечные/дробные/выходящие за диапазон целые отклоняются до преобразования. Сырой bool сохраняется целым; float в диапазоне binary32 округляется. Выход записывается только при успехе.
- [fvm_pbj_number_grid_run](FVM_PBJ_NUMBER_GRID_RUN.ru.md): единый обход сетки, снимок входов, координаты только во float-банке, опрос и функция выборки. При отказе отсчёта сохраняется его выход и хвост; completed указывает число завершённых отсчётов.
- [fvm_pbj_number_grid_run_range](FVM_PBJ_NUMBER_GRID_RUN_RANGE.ru.md): ограниченный интервал общей сетки для кооперативного исполнения с абсолютным следующим индексом.
- Старые float-конструкторы по-прежнему не принимают целые входы; старые исполнители отвергают такой план. Освобождение прежним [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md).

На границе AS3 конечные числовые ячейки int/bool в диапазоне signed16 усекаются к нулю; bool сохраняет полученное сырое целое. Пустой/короткий Array и отсутствующие собственные элементы дополняются нулём; лишние ячейки игнорируются. Замена или отсутствие дескриптора ShaderParameter использует исходные метаданные (или ноль), а не заменившее его значение. Null/undefined в value самого дескриптора пока восстанавливает метаданные во FlashVM. Явные нечисловые ячейки, неконечные и выходящие за диапазон значения отклоняются без изменения цели ShaderJob. C-хост по-прежнему требует точных signed32; преобразование происходит только на границе AS3. Историческое поведение null-value и выхода за диапазон ещё требует проверки.

Основания: закреплённые исторические трассы [int и bool](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_parameters_int_vs_bool/output.txt), [ширина bool-массива](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_parameters_bool/output.txt) и [замена дескриптора](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/pixelbender_shaderdata_setter/output.txt). Отдельная [эталонная реализация](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/core/src/pixel_bender.rs) также дополняет пропуски нулями. Новые исходные тесты FlashVM проверяют эти пути без сохранения тестовых SWF в Git.

[Тест](../tests/pbj_number.c) · [Туториал C](../examples/embedding/pbj_number/README.ru.md) · [Туториал AS3](../examples/actionscript/swf10_shader_number/README.ru.md).

Все входные квалификаторы кроме 2 используют общий нормализованный [типизированный API](FVM_PBJ_PARAMETER_INFO.ru.md), включая точные целые и матрицы. Несколько выходов float следуют [правилу последнего](FVM_PBJ_LAST_OUTPUT.ru.md); целые/матричные выходы не поддерживаются.

Явный [конструктор профиля](FVM_PBJ_NUMBER_PLAN_CREATE_PROFILE.ru.md) позволяет обнулять только последний выбранный выход при каждом отсчёте. AS3 выбирает исторический профиль; старый конструктор остаётся строгим, чтение произвольных незаписанных временных регистров по-прежнему отвергается.

[Аффинная сетка PBJ](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md) · [Удерживаемый Shader-стиль](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md).

[Опрос подготовки](PBJ_PREPARE_POLL.ru.md) прерывает компиляцию и анализ дополнения с прежним транзакционным владением планом.

Сырые bool на границе API не нормализуются. Конечный CPU-профиль [XOR/B2I/ANY/ALL](PBJ_FLOAT_PLAN.ru.md) проверяет канонические 0/1 только при вычислении этих команд; неканонический операнд вызывает отказ без публикации текущего отсчёта.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_grid_run_range` | function | [include/flashvm/pbj_number_plan.h:68](../include/flashvm/pbj_number_plan.h#L68) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../include/flashvm/pbj_number_plan.h#L37) |
<!-- source-links:end -->
