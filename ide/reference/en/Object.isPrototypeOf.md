# Object.isPrototypeOf

[Русский](../ru/Object.isPrototypeOf.md)

Check whether this object occurs in another object's prototype chain.

## Syntax

```actionscript
isPrototypeOf(theClass:Object):Boolean
```

## Parameters

- `theClass` — Object whose prototype chain is inspected.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var item = new Object();
trace(Object.prototype.isPrototypeOf(item)); // true
```

## See also

[Object](Object.md) · [Object.hasOwnProperty](Object.hasOwnProperty.md) · [FlashVM implementation guide](../../../flashVM/doc/OBJECT_PROPERTY_QUERIES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#isPrototypeOf%28%29)
