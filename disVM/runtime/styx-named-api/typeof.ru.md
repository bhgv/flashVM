# Styxnamed.typeof

[English](typeof.md) · [Styxnamed](../STYX-NAMED-VALUES.ru.md) · [Module](../../module/styxnamed.m) · [Source](../../limbo/styxnamed_table.b)

```limbo
typeof(table: ref Table): string
```

Загрузите и инициализируйте Styxnamed. Передайте `ref Table` или
выбранный слот, например `table["key"]`. У нативного экспорта функция
возвращает объявленный тип `int`, `big` или `string` без чтения
значения. У динамической ячейки она возвращает тип хранимого значения
на момент вызова. Чтение общей ячейки может выполнять I/O. Для `nil`
результат — `"null"`. Закрытая проекция и неверный путь вызывают
исключение.

```limbo
typeof: import named;
kind := typeof(table["amount"]);
```
