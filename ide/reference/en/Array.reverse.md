# Array.reverse

[Русский](../ru/Array.reverse.md)

Reverse the order of the array’s elements in place.

## Syntax

```actionscript
values.reverse():Void
```

## Result and errors

The classic signature is `Void`. FlashVM returns its receiver after a successful reversal. Use the mutated array for portable AS2 code. The loaded profile uses its own stored data and property-attribute rules. On a failure during mutation some earlier entries may have moved.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `30,20,10`.

```actionscript
var values = [10, 20, 30];
values.reverse();
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array](Array.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_REVERSE.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#reverse%28%29)
