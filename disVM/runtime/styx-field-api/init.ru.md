# Styxfield.init

[English](init.md) · [Руководство](../STYX-NATIVE-FIELDS.ru.md) · [Объявление](../../module/styxfield.m#L23) · [Реализация](../../limbo/styxfield.b#L20)

```limbo
init: fn();
```

Загружает и инициализирует Sys, Styxnodes и Styxmodref для экземпляра
Styxfield. Вызывайте один раз в процессе-публикаторе до передачи
экземпляра другим процессам и вызова [publishint](publishint.ru.md).
Загрузка может ждать файловых операций. Функция ничего не возвращает
и вызывает исключение при отсутствии зависимости. Экземпляр хранит
загруженные модули для всех запущенных через него владельцев полей.

Подключите `sys.m`, `styxmodref.m` и `styxfield.m` или используйте
`styxnamed.m`, который подключает объявление Styxmodref.

```limbo
fields := load Styxfield Styxfield->PATH; # Загружаем адаптер из текущего пространства имён.
if (fields == nil) {
    raise "missing Styxfield"; # Останавливаемся до публикации полей.
}
fields->init();
```
