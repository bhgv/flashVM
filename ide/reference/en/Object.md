# Object

[Русский](../ru/Object.md)

Create a dynamic record and store named fields on it. Extend a shared prototype when several records should share behavior.

## Syntax

```actionscript
Object()
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var item = new Object();
item.title = "Report";
trace(item.title); // Report
```

## See also

[Object.hasOwnProperty](Object.hasOwnProperty.md) · [Object.isPrototypeOf](Object.isPrototypeOf.md) · [Object.addProperty](Object.addProperty.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_OBJECT_COERCION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html)
