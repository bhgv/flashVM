# Error.toString

[Русский](../ru/Error.toString.md)

Return the error message. FlashVM retrieves the message property of the receiver for a loaded SWF. Include name separately when formatting a diagnostic.

## Syntax

```actionscript
toString():String
```

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 7 through 8. The implementation is shared by the standalone and DisVM-paired players. FlashVM implementation was introduced in [0.9](../../../flashVM/doc/ERROR_CHECKPOINT.md).

## Example

This example uses the classic AS2 constructor. Running it takes a compiler that lowers the `new` operator.

```actionscript
var err = new Error("Invalid width");
trace(err.name + ": " + err.toString());
```

## See also

[Error](Error.md) · [Error.message](Error.message.md) · [Error.name](Error.name.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Error.html#toString%28%29)
