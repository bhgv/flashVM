# fir_abc_document

[English](fir_abc_document.md) · [Объявление](../include/fir_abc_class.h) · [Реализация](../compiler/abc_program.c)

`fir_abc_document(output, entry, unit, declarations, providers, count,
optimize, source, diagnostic, error, capacity)` из `fir1_ir` собирает
документ ABC 46.16. Передайте разобранный FIR конструктора в `entry`,
`unit` и `declarations` из [компилятора исходников](fir_source_abc_class.ru.md)
и `count` различных поставщиков `providers`. Модуль `entry` принадлежит
вызывающему и переиспользуется при разборе методов.

`optimize` равен 1 для проверенной оптимизации и 0 для обычного понижения.
`source` задаёт имя `debugfile` для каждого тела. NULL исключает исходные
позиции. Обязательный `diagnostic` получает ошибки исходников. Необязательный
`error` принимает `capacity` байтов. После записи полного блока возвращается
1. Ошибка компиляции сохраняет `output`. Ошибка вывода может оставить
префикс. Потоки и декларации заимствуются. Разбор FIR выполняется
последовательно с другими вызовами общего парсера.

Передайте полное имя документа при упаковке блока
[в фильм](../../../linker/swl_link_abc_movie.ru.md) или
[в авторский таймлайн](../../../linker/swl_link_abc_scene.ru.md).
