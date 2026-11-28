# info.symbol(name)

[English](STYX_RPC_INFO_SYMBOL.md) · [Реализация](../src/styxrpc/module_info.c#L128) · [Обзор](STYX_RPC_MODULE_INFO.ru.md)

## Синтаксис и параметры

```actionscript
info.symbol(name)
```

`info` — Object, возвращённый при чтении описания модуля. `name` — String с точным именем с учётом регистра, например `Step`, `Entry` или составное имя `Entry.Initial`. Передайте одну строку. Поиск выполняется локально по снимку.

## Результат и ошибки

Для отсутствующего имени возвращается `undefined`. У найденного Object есть `kind` (`constant`, `type`, `function`, `variable` или `exception`), `declaration` (исходник Limbo), `encoding` (`i`, `b`, `y`, `f`, `s` или пустая String) и `value`. Если скаляр отсутствует, `value` равен `undefined`. `int`, `byte` и конечный `real` возвращаются как Number. `big` возвращается как Number в диапазоне безопасных целых ±9007199254740991 и как десятичная String за его пределами. `string` возвращается как String с длиной. У функции также есть точная беззнаковая 32-битная `signature` как Number. Для составного имени `declaration` может содержать весь ADT.

## Время жизни и ожидание

Храните снимок или ссылку на метод `symbol` в его контексте AS. Сетевого ввода-вывода нет. Сохранённое описание остаётся неизменным. Возможна ошибка аргумента, выделения памяти или диапазона объявленного числа. У результата свойства данных. Их изменение не затрагивает последующий поиск или владельца Dis.

## Пример

```actionscript
var step = info.symbol("Step");
var entry = info.symbol("Entry");
var initial = info.symbol("Entry.Initial");
```

[Декларация модуля из примера](../../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m) · [Полный пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
