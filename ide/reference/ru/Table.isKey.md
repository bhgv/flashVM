# Table.isKey

[English](../en/Table.isKey.md)

Проверяет собственный ключ `key`, строковый или точный неотрицательный числовой. Возвращает `true` и для записей со значением `null` или `undefined`. Числовые и строковые ключи независимы. Вызов не читает живые значения.

## Синтаксис

```actionscript
isKey(key:Object):Boolean
```

## Пример

```actionscript
var t = table { 3: nil };
trace(t.isKey(3));
trace(t.isKey("3"));
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Table](Table.md) · [Table.keys](Table.keys.md) · [Реализация](../../../flashVM/src/standard/table_methods.cpp)
