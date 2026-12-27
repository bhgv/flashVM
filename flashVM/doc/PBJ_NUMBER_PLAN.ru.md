# Точные числовые входы PBJ

[English](PBJ_NUMBER_PLAN.md) · [Float-план](PBJ_FLOAT_PLAN.ru.md) · [ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md)

[Заголовок C90](../include/flashvm/pbj_number_plan.h) расширяет прежний неизменяемый план. Нет второго декодера, исполнителя или JIT-реализации.

- [fvm_pbj_number_plan_create](FVM_PBJ_NUMBER_PLAN_CREATE.ru.md): разрешает float, матрицы и int/bool 1–4 как входы; текстуры только при sampled != 0. Для int/bool нужен бит банка 0x8000 и соответствующая маска каналов. Объявления не пересекаются внутри банка; один индекс допустим в разных банках. Выход остаётся float-вектором.
- [fvm_pbj_number_plan_run](FVM_PBJ_NUMBER_PLAN_RUN.ru.md): double точно хранит signed32. Неконечные/дробные/выходящие за диапазон целые отклоняются до преобразования. Сырой bool сохраняется целым; float в диапазоне binary32 округляется. Выход записывается только при успехе.
- [fvm_pbj_number_grid_run](FVM_PBJ_NUMBER_GRID_RUN.ru.md): единый обход сетки, снимок входов, координаты только во float-банке, опрос и функция выборки. При отказе отсчёта сохраняется его выход и хвост; completed указывает число завершённых отсчётов.
- Старые float-конструкторы по-прежнему не принимают целые входы; старые исполнители отвергают такой план. Освобождение прежним [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md).

AS3 использует консервативное историческое подмножество точных signed16 в плотном числовом Array; null/undefined восстанавливает исходные метаданные либо нули. C-хост принимает signed32 без округления. Приведение других типов, дробных и выходящих за signed16 значений AS3 не заявлено совместимым.

[Тест](../tests/pbj_number.c) · [Туториал C](../examples/embedding/pbj_number/README.ru.md) · [Туториал AS3](../examples/actionscript/swf10_shader_number/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_grid_run` | function | [include/flashvm/pbj_number_plan.h:47](../include/flashvm/pbj_number_plan.h#L47) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../include/flashvm/pbj_number_plan.h#L37) |
<!-- source-links:end -->
