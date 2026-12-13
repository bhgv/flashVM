# fir_abc_module

[English](fir_abc_module.md) · [Объявление](../include/fir_abc_project.h) · [Проверка ссылок](fir_abc_check_links.ru.md)

`fir_abc_module(output, module, unit, source, error, capacity)` использует
`fir1_ir` и записывает блок ABC 46.16 в поток `output`. `module` содержит
заимствованный FIR. `unit` задаёт имя и число параметров Number функции
пакета либо описывает скрипт запуска. NULL выбирает обычный скалярный
скрипт. `source` задаёт имя для debugfile, а NULL отключает позиции.
`error` и `capacity` описывают необязательный буфер сообщения.

Успех возвращает 1. При ошибке проверки или понижения вывод сохраняется.
Ошибка записи может оставить префикс. Вызывающий закрывает поток и
может упаковать блоки через [SWL](../../../linker/swl_link_abc_movie.ru.md).
