# Table.isKey

[Русский](../ru/Table.isKey.md)

Check the table’s own `key`, a String or an exact nonnegative numeric key. Returns `true` for present entries whose value is `null` or `undefined`. Numeric and string keys are independent. This call leaves live values unread.

## Syntax

```actionscript
isKey(key:Object):Boolean
```

## Example

```actionscript
var t = table { 3: nil };
trace(t.isKey(3));
trace(t.isKey("3"));
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Table](Table.md) · [Table.keys](Table.keys.md) · [Implementation](../../../flashVM/src/standard/table_methods.cpp)
