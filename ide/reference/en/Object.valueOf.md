# Object.valueOf

[Русский](../ru/Object.valueOf.md)

Return the value used by numeric or primitive conversion. A plain Object's default implementation returns the receiver itself.

## Syntax

```actionscript
valueOf():Object
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var item = new Object();
item.count = 3;
item.valueOf = function() { return this.count; };
trace(Number(item)); // 3
```

## See also

[Object](Object.md) · [Object.toString](Object.toString.md) · [Number](Number.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_OBJECT_COERCION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#valueOf%28%29)
