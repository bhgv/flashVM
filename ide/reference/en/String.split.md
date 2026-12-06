# String.split

[Русский](../ru/String.split.md)

Divide a String into parts wherever a delimiter occurs.

## Syntax

```actionscript
text.split([delimiter:String[, limit:Number]]):Array
```

## Parameters

- `delimiter` — Text used as the separator. An empty delimiter on a loaded SWF 6–8 splits into UTF-16 units. SWF 5 defaults an omitted delimiter to comma and keeps the whole string for explicit empty delimiter.
- `limit` — Optional maximum field count. The loaded profile converts it to signed Int32 and bounds a negative count to zero. Historical whole-string cases can return one field regardless of the limit.

## Result and errors

Returns a new Array of fields. Matching uses the supplied delimiter’s exact UTF-16 units. Retain the returned fields as needed. Conversion, allocation and execution-limit errors can propagate.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `north + east`, which are the first two fields.

```actionscript
var address = "north/east/west";
var parts = address.split("/", 2);
trace(parts.join(" + "));
```

[String.indexOf](String.indexOf.md) · [Array.join](Array.join.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_SPLIT.md) · [Implementation](../../../flashVM/src/standard/string.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#split%28%29)
