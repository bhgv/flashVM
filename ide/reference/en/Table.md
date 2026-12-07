# Table

[Русский](../ru/Table.md)

Hybrid table with separate numeric and string keys. `new Table()` creates an empty one. Table literals use the same methods. A string key such as `"2"` is independent of the numeric key `2`. Values can include other tables and live bindings.

## Syntax

```actionscript
new Table():Table
```

## Example

```actionscript
var t = new Table();
t[2] = "north";
t["2"] = "label";
trace(t.isKey(2));
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Table.isKey](Table.isKey.md) · [Table.keys](Table.keys.md) · [Table.slice](Table.slice.md) · [Table.iterator](Table.iterator.md) · [Implementation](../../../flashVM/src/standard/table_methods.cpp)
