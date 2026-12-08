# Limboscript.sources

[English](LIMBOSCRIPT-SOURCES.md) · [Отладчик DisVM](DEBUGGER.ru.md)

```limbo
include "limboscript.m";
scripts := load Limboscript Limboscript->PATH;
files := scripts->sources(data, name, instructions);
```

Передайте байты `data` карты Limbo `.sbl` размером до 4 МиБ. Точное имя
модуля `name` и исходное число инструкций `instructions` подтверждают
соответствие загруженному образу. Значения `nil` и `0` позволяют узнать
эти два поля по карте ещё не загруженного модуля.

Ответ представляет собой ограниченную копию ASCII вида `namehex count;pathhex;...`.
После каждого пути идёт разделитель. Число инструкций записывается десятичным
числом. Имена и пути передаются байтами UTF-8 в строчном hex. Ошибка данных
или несовпадение модуля возвращает `nil`. Вызывающая задача ожидает разбора
вне управляемого исполнения и владеет возвращённой строкой. Сервис не открывает файлы.

[Координаты исходника](LIMBOSCRIPT-SYMBOLS.ru.md) · [Объявление модуля](../module/limboscript.m)
