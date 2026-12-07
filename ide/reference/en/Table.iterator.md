# Table.iterator

[Русский](../ru/Table.iterator.md)

Create a local [TableIterator](TableIterator.md) over the current set of keys. Each call to `next()` reads the current value for a retained key and skips deleted entries. Keys inserted later are outside the snapshot. The iterator retains its Table and can wait when reading a live slot.

## Syntax

```actionscript
iterator():TableIterator
```

## Example

```actionscript
var t = table { name: "lab" };
var rows = t.iterator();
var pair = rows.next();
trace(pair[1]);
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Table](Table.md) · [TableIterator.next](TableIterator.next.md) · [Table.keys](Table.keys.md) · [Implementation](../../../flashVM/src/standard/table_methods.cpp)
