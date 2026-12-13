# fir_abc_class_dispose

[English](fir_abc_class_dispose.md) · [Объявление](../include/fir_abc_class.h) · [Реализация](../compiler/source_class.c)

`fir_abc_class_dispose(source)` из `fir1_source_api` закрывает собственные
потоки конструктора и методов и освобождает таблицу членов.
Передайте результат [fir_source_abc_class](fir_source_abc_class.ru.md),
нулевую таблицу или NULL. Функция обнуляет переданную структуру и
ничего не возвращает. Вызывайте после последнего использования
заимствованных членов и потоков. Потоки input и entry закрывает вызывающий.
