# Object.hasOwnProperty

[Русский](../ru/Object.hasOwnProperty.md)

Test whether the given property exists on the object itself. Inherited prototype members are outside this test.

## Syntax

```actionscript
hasOwnProperty(name:String):Boolean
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
trace(item.hasOwnProperty("count")); // true
trace(item.hasOwnProperty("toString")); // false
```

## See also

[Object](Object.md) · [Object.isPropertyEnumerable](Object.isPropertyEnumerable.md) · [FlashVM implementation guide](../../../flashVM/doc/OBJECT_PROPERTY_QUERIES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#hasOwnProperty%28%29)
