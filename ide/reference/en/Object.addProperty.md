# Object.addProperty

[Русский](../ru/Object.addProperty.md)

Install a property with callbacks for reading and writing it. This lets a validated virtual field share state with other fields.

## Syntax

```actionscript
addProperty(name:String, getter:Function, setter:Function):Boolean
```

## Parameters

- `name` — Property name inside the object.
- `getter` — Function called with this set to the receiver and no arguments.
- `setter` — Function receiving the assigned value. Use null for a property without a setter.

## Result and behavior

Returns true when the property is installed. A failed installation leaves the existing method or property available.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var item = new Object();
item.count = 3;
var read = function() { return this.count * 2; };
var write = function(n) { this.count = n / 2; };
item.addProperty("doubleCount", read, write);
item.doubleCount = 12;
trace(item.count); // 6
```

## See also

[Object](Object.md) · [Object.watch](Object.watch.md) · [FlashVM implementation guide](../../../flashVM/doc/OBJECT_ADD_PROPERTY_FLAGS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#addProperty%28%29)
