# Конечный текстурный план PBJ и сетка

[English](PBJ_SAMPLE_PLAN.md) · [Float-план](PBJ_FLOAT_PLAN.ru.md) · [Сетка](PBJ_GRID.ru.md) · [Туториал](../examples/embedding/pbj_sample_plan/README.ru.md)

Расширение использует исходный проверенный неизменяемый план и частный регистровый буфер; второго исполнителя нет. [pbj_sample_plan.h](../include/flashvm/pbj_sample_plan.h) открывает четыре дополнения:

- [fvm_pbj_float_plan_create_sampled](FVM_PBJ_FLOAT_PLAN_CREATE_SAMPLED.ru.md): допустить объявления текстур версии 1 и sampleNearest/sampleLinear с двумя инициализированными float-координатами и объявленным числом выходных каналов либо полным назначением RGBA с дополнением нулями.
- [fvm_pbj_float_texture_channels](FVM_PBJ_FLOAT_TEXTURE_CHANNELS.ru.md): запрос числа каналов текстуры по индексу формата независимо от жизни источника.
- [fvm_pbj_float_plan_run_sampled](FVM_PBJ_FLOAT_PLAN_RUN_SAMPLED.ru.md): вычислить один отсчёт с функцией выборки хоста, возвращающей конечные float-ячейки.
- [fvm_pbj_float_grid_run_sampled](FVM_PBJ_FLOAT_GRID_RUN_SAMPLED.ru.md): исполнить тот же план по строкам сетки, с отдельными состояниями выборки и опроса бюджета.

Вызовы create/run/grid без текстур сохраняют прежние правила допуска. Функция выборки может использовать [fvm_pbj_texture_sample](FVM_PBJ_TEXTURE_SAMPLE.ru.md) для конечного упакованного float-представления. C-помощник использует ближайшую/четырёхточечную линейную фильтрацию и явные политики прижатия к краю либо нуля вне центра. [Руководство текстур](PBJ_TEXTURE.ru.md).

См. [текстурные входы синхронного ShaderJob](AVM2_SWF10_SHADER_JOB.ru.md). Структурные ветви пропускают вызовы выборки невыбранного пути; [регрессия](../tests/pbj_flow.c) проверяет отсутствие вызова хоста и откат при ошибке выбранной выборки. Конечные матричные входы и произведения используют [тот же план](PBJ_FLOAT_PLAN.ru.md). [BitmapData.applyFilter](AVM2_SWF10_SHADER_FILTER.ru.md) использует текстурное расширение; фильтры списка отображения/заливки, GPU, публичные целочисленные параметры и прочие целочисленные/логические команды, а также общая историческая точность краёв/альфы/округления открыты. См. [тесты из исходника](../tests/pbj_sample_plan.c) и [тесты текстуры](../tests/pbj_texture.c).

Разметка команд выборки и различия правил границ сверены с закреплёнными [парсером Ruffle](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/render/pixel_bender/src/parser.rs) и [заметками рендерера](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/render/wgpu/src/pixel_bender.rs); реализация — нативный C90 FlashVM.

План с выборкой использует общее [правило последнего выхода](FVM_PBJ_LAST_OUTPUT.ru.md) и трактовку входных квалификаторов. Время жизни и число объявленных каналов текстуры не меняются.

Допускается также полное назначение RGBA для текстуры из 1–3 каналов. Функция выборки по-прежнему получает объявленное число каналов; план дополняет хвост нулями. Произвольные несовпадающие частичные маски не поддерживаются. Значения дополнения — правило конечного CPU-профиля, а не паритет исторического GPU. Все четыре независимые исторические программы деления float1/2/3/4 совпадают по каждой ячейке двухстрочной сетки. Программа float1 делит четыре физических канала, но выходом объявлен только R.

Общее [доказательство для дополнения](../src/capi/pbj_float_padding.c) отслеживает каналы, целиком происходящие из синтетических нулевых ячеек. Обратный проход от последнего объявленного выхода учитывает чтения до перезаписи: все явные источники, в том числе координаты выборок и прежние каналы назначения бинарных команд. Только ошибка области определения или диапазона в доказанно нечитаемом скалярном результате из дополнения заменяется конечным нулём. Реальный операнд, последующее чтение, вывод дополнительного канала либо отказ функции выборки по-прежнему дают ошибку без изменения результата. Команды и выборки не пропускаются; конечные вычисления сохраняют значение. Доказательство отключено для планов с ветвлением, векторными редукциями, матричными и типизированными командами. Это консервативное правило совместимости CPU, не произвольные NaN/Inf и не паритет GPU. См. [туториал текстур](../examples/actionscript/swf10_shader_texture/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_float_grid_run_sampled` | function | [include/flashvm/pbj_sample_plan.h:56](../include/flashvm/pbj_sample_plan.h#L56) |
| `fvm_pbj_float_plan_create_sampled` | function | [include/flashvm/pbj_sample_plan.h:35](../include/flashvm/pbj_sample_plan.h#L35) |
| `fvm_pbj_float_plan_run_sampled` | function | [include/flashvm/pbj_sample_plan.h:49](../include/flashvm/pbj_sample_plan.h#L49) |
| `fvm_pbj_float_texture_channels` | function | [include/flashvm/pbj_sample_plan.h:41](../include/flashvm/pbj_sample_plan.h#L41) |
| `fvm_pbj_texture_sample` | function | [include/flashvm/pbj_texture.h:54](../include/flashvm/pbj_texture.h#L54) |
<!-- source-links:end -->
