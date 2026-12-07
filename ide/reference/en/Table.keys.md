# Table.keys

[Русский](../ru/Table.keys.md)

Return a fresh Array of the own numeric and string keys. Numeric keys come first. The order within either group is unspecified. A live slot contributes its key without a read. Supports up to 65,536 keys.

## Syntax

```actionscript
keys():Array
```

## Example

```actionscript
var t = table { 3: nil, name: "lab" };
trace(t.keys().length);
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Table](Table.md) · [Table.iterator](Table.iterator.md) · [Table.isKey](Table.isKey.md) · [Implementation](../../../flashVM/src/standard/table_methods.cpp)
