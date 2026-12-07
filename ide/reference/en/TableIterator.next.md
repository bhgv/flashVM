# TableIterator.next

[Русский](../ru/TableIterator.next.md)

Advance the cursor and return `[key, value]`. Returns `undefined` after the last entry. Each pair is an Array. Its first part keeps the type of the key. Its second part reflects the value at the time of the call and may wait for a live owner.

## Syntax

```actionscript
next():Array
```

## Example

```actionscript
var t = table { name: "lab" };
var rows = t.iterator();
var pair = rows.next();
while (pair) {
    trace(pair[0]);
    pair = rows.next();
}
```

FlashVM extension for AS1/AS2. DisVM is optional.

[TableIterator](TableIterator.md) · [Table.iterator](Table.iterator.md) · [Implementation](../../../flashVM/src/standard/table_methods.cpp)
