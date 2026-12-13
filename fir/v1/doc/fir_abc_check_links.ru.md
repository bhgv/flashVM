# fir_abc_check_links

[English](fir_abc_check_links.md) · [Объявление](../include/fir_abc_project.h) · [Генерация](fir_abc_module.ru.md)

`fir_abc_check_links(module, unit, providers, count, diagnostic, error, capacity)`
принимает проверенный FIR и метаданные исходника AS3. `providers` —
заимствованный массив из `count` единиц с различными экспортами.
Сборка проекта передаёт его после проверки повторных определений.
Внешний ABC может заполнить `optional_parameters` и `variadic` в
[FirAbcSourceUnit](../include/fir_abc_project.h). Функция сверяет явные
импорты и допустимое число аргументов Number. Кадровый обработчик
вызывает функцию пакета без аргументов.
Нативные базы `Sprite` и `MovieClip` предоставляет плеер.

При успехе возвращается 1. При отказе функция возвращает ноль и
заполняет обязательный `diagnostic` и необязательный буфер `error` на
`capacity` байтов. Ошибка импорта содержит диапазон UTF-8, ошибка вызова
содержит строку оператора. Входы заимствуются, потоки не открываются.
Для упаковки ABC используется [SWL](../../../linker/swl_link_abc_movie.ru.md).
