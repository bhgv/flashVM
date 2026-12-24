# fir_abc_document_span

[English](fir_abc_document_span.md) · [Объявление](../include/fir_abc_class.h) · [Реализация](../compiler/abc_program.c)

`fir_abc_document_span(output, entry, unit, declarations, providers, count,
optimize, source, first_line, last_line, diagnostic, error, capacity)`
использует правила вывода, диагностики и владения
[`fir_abc_document`](fir_abc_document.ru.md). Два дополнительных аргумента
задают включительные границы по строкам входного исходника, считая с 1.
При заданном `source` строка `first_line` получает номер 1, позиции за
границами пропускаются. Два нуля сохраняют исходную нумерацию. NULL в
`source` исключает отладочные позиции.

Например, IDE добавляет служебный заголовок перед скриптом MovieClip и
передаёт 2 в `first_line`, а в `last_line` — номер последней строки
скрипта. Вторая строка входа становится первой в отладчике. Диагностика
сохраняет входные номера, чтобы вызывающий код мог пересчитать их при показе скрипта.
[Компилятор проекта сцены](../../../disVM/compiler/abc_project.c)

Для нескольких пользовательских участков в классе используйте
[fir_abc_document_ranges](fir_abc_document_ranges.ru.md).
