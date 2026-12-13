# fir_source_abc_module

[English](fir_source_abc_module.md) · [Объявление](../include/fir_abc_project.h) · [Сборка проекта](../../../ide/COMPILER-SERVICE.ru.md#проекты-as3)

`fir_source_abc_module(input, output, unit, error, capacity, diagnostic)`
из `fir_abc_project.h` преобразует один исходник AS3 в текстовый FIR с
метками. Подключите `fir1_source_api` и `fir1_io`. Потоки `input` и
`output` принадлежат вызывающему. `unit` указывает на обязательную
структуру деклараций. `error` и `capacity` задают необязательный буфер,
`diagnostic` получает первую ошибку с байтовым диапазоном UTF-8.

Успех возвращает 1. При отказе исходника FIR не записывается. Разобранное
имя экспорта сохраняется для указания на ошибочную зависимость.
Ошибка записи может оставить префикс. Вызовы с другими входами FIR
проводятся последовательно.

Перед выпуском фильма выполните [проверку ссылок](fir_abc_check_links.ru.md).
Для объявленных членов экземпляра используйте [fir_source_abc_class](fir_source_abc_class.ru.md).
