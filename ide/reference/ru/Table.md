# Table

[English](../en/Table.md)

Создаёт локальную таблицу с независимыми числовыми и строковыми ключами. Сессия VFS для создания не нужна.

```actionscript
var table = new Table();
table[1] = 42;
table["1"] = "label";
trace(table[1]);
```
