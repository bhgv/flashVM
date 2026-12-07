# Object.isPropertyEnumerable

[Русский](../ru/Object.isPropertyEnumerable.md)

Check whether the object's own property is eligible for enumeration, for example in for…in.

## Syntax

```actionscript
isPropertyEnumerable(name:String):Boolean
```

## Parameters

- `name` — Property name inside the object.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var item = new Object();
item.count = 3;
trace(item.isPropertyEnumerable("count")); // true
```

## See also

[Object](Object.md) · [Object.hasOwnProperty](Object.hasOwnProperty.md) · [FlashVM implementation guide](../../../flashVM/doc/OBJECT_PROPERTY_QUERIES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#isPropertyEnumerable%28%29)
