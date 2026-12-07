# vfs.newTable

[English](../en/vfs.newTable.md)

Создаёт пустую гибридную таблицу с раздельными пространствами числовых и строковых ключей.

## Синтаксис

```actionscript
vfs.newTable():Object
```

## Результат и поведение

Таблица принадлежит текущему контексту. Она может хранить циклы и участвует в обычной сборке мусора. Выделение происходит локально без ввода-вывода.

## Доступность

- Расширение FlashVM для смонтированной сессии с DisVM. Вызывайте из ролика или рабочего контекста, предоставляющего vfs.

## Пример

```actionscript
var table = vfs.newTable();
table[2] = 7;
table["2"] = "name";
trace(table[2]); // 7
trace(table["2"]); // name
```

## См. также

[vfs](vfs.md) · [vfs.pack](vfs.pack.md) · [vfs.unpack](vfs.unpack.md) · [vfs.packSparse](vfs.packSparse.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STYX_RPC_NEW_TABLE.ru.md)
