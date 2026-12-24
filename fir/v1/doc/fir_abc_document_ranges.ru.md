# fir_abc_document_ranges

[English](fir_abc_document_ranges.md) · [Объявление](../include/fir_abc_class.h) · [Реализация](../compiler/abc_document_ranges.inc)

`fir_abc_document_ranges(output, entry, unit, declarations, providers, count,
ranges, range_count, diagnostic, error, capacity)` использует правила для
потоков, деклараций, ошибок и последовательных вызовов
[`fir_abc_document`](fir_abc_document.ru.md).

Передайте `range_count` упорядоченных непересекающихся диапазонов
`FirAbcSourceRange`. У каждого диапазона есть путь исходника и включительные
границы входных строк с единицы. Сгенерированный метод или замыкание использует
диапазон первой пользовательской позиции. Отладочные строки отсчитываются
от единицы внутри диапазона. У служебных методов без пользовательских строк
позиции исходника отсутствуют. Диапазоны и пути заимствуются до возврата.
Код выпускается без оптимизации.

Компилятор сцены использует группы диапазонов для скриптов одного таймлайна
MovieClip. [Индекс исходников сцены](../../../disVM/compiler/abc_project_index.inc)
