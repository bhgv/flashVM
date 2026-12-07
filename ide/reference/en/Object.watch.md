# Object.watch

[Русский](../ru/Object.watch.md)

Observe a write to a named property. The callback sees the old and proposed values and returns the value to store.

## Syntax

```actionscript
watch(name:String, callback:Function, [userData:Object]):Boolean
```

## Parameters

- `name` — Property name inside the object.
- `callback` — Invoked with (name, oldValue, newValue, userData). Return the value to store.
- `userData` — Optional value carried to each callback.

## Result and behavior

Returns whether the watch was installed. Objects retain the callback until removal. Watchers inspect stored old data, which can differ from a value produced by a getter.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var item = new Object();
item.count = 3;
var cap = function(name, oldValue, incoming, limit) { return Math.min(incoming, limit); };
item.watch("count", cap, 10);
item.count = 25;
trace(item.count); // 10
item.unwatch("count");
```

## See also

[Object](Object.md) · [Object.unwatch](Object.unwatch.md) · [Object.addProperty](Object.addProperty.md) · [FlashVM implementation guide](../../../flashVM/doc/OBJECT_LEGACY_WATCH.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#watch%28%29)
