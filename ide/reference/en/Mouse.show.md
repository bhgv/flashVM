# Mouse.show

[Русский](../ru/Mouse.show.md)

Request a visible cursor for the current host input context.

## Syntax

```actionscript
show():Number
```

## Result and behavior

Returns the previous visibility request as 0 or 1. The host applies the new request to its cursor.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.609 introduced this implementation. Available when the FlashVM host installs Mouse. Desktop applies the request to its cursor.

## Example

```actionscript
var previous = Mouse.show();
trace(previous);
Mouse.hide();
```

## See also

[Mouse](Mouse.md) · [Mouse.hide](Mouse.hide.md) · [FlashVM implementation guide](../../../flashVM/doc/MOUSE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html#show%28%29)
