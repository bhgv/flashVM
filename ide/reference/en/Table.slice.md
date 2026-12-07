# Table.slice

[Русский](../ru/Table.slice.md)

Copy present numeric slots in the half-open interval `[first, end)`. Both bounds are exact integers from 0 to 4,294,967,295. An omitted first starts at 0. An omitted end includes every supported key. Original indices and gaps are preserved. The new Table holds shallow values. A live slot is sampled and can wait for its owner.

## Syntax

```actionscript
slice([first:Number=0], [end:Number]):Table
```

## Example

```actionscript
var t = table { 2: "second", 7: "seventh" };
var sample = t.slice(1, 5);
trace(sample[2]);
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Table](Table.md) · [Table.isKey](Table.isKey.md) · [Table.keys](Table.keys.md) · [Implementation](../../../flashVM/src/standard/table_methods.cpp)
