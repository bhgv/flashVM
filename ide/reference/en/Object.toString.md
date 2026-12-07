# Object.toString

[Русский](../ru/Object.toString.md)

Return a textual representation, used by string conversion. Plain objects use the default object description until a custom method is installed.

## Syntax

```actionscript
toString():String
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var item = new Object();
item.count = 3;
item.toString = function() { return "Count " + this.count; };
trace(item.toString()); // Count 3
```

## See also

[Object](Object.md) · [Object.valueOf](Object.valueOf.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_OBJECT_COERCION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#toString%28%29)
