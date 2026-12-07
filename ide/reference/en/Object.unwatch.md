# Object.unwatch

[Русский](../ru/Object.unwatch.md)

Remove the watch for a named property and allow later writes to proceed without that callback.

## Syntax

```actionscript
unwatch(name:String):Boolean
```

## Parameters

- `name` — Property name inside the object.

## Result and behavior

Returns true if a matching watch was removed.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var item = new Object();
item.count = 3;
item.watch("count", function(name, oldValue, incoming) { return 1; });
trace(item.unwatch("count")); // true
item.count = 5;
trace(item.count); // 5
```

## See also

[Object](Object.md) · [Object.watch](Object.watch.md) · [FlashVM implementation guide](../../../flashVM/doc/OBJECT_LEGACY_WATCH.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#unwatch%28%29)
