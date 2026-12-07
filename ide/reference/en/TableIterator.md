# TableIterator

[Русский](../ru/TableIterator.md)

A local cursor from [Table.iterator](Table.iterator.md). It retains a snapshot of keys and the source Table. Keep and use it in the creating FlashVM context.

## Syntax

```actionscript
var cursor = table.iterator();
```

## Example

```actionscript
var t = table { name: "lab" };
trace(t.iterator().next()[0]);
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Table.iterator](Table.iterator.md) · [TableIterator.next](TableIterator.next.md) · [Implementation](../../../flashVM/src/standard/table_methods.cpp)
