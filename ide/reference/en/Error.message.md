# Error.message

[Русский](../ru/Error.message.md)

Read or change the explanation attached to this exception. In FlashVM, the constructor preserves the supplied value. Pass a string if callers expect text.

## Syntax

```actionscript
message:String
```

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 7 through 8. The implementation is shared by the standalone and DisVM-paired players. FlashVM implementation was introduced in [0.9](../../../flashVM/doc/ERROR_CHECKPOINT.md).

## Example

This example uses the classic AS2 constructor. Running it takes a compiler that lowers the `new` operator.

```actionscript
var err = new Error("Missing configuration");
trace(err.message);
```

## See also

[Error](Error.md) · [Error.toString](Error.toString.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Error.html#message)
