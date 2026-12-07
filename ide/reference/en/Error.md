# Error

[Русский](../ru/Error.md)

Create an exception value with a message. Pass the object to throw and read it from a catch handler.

## Syntax

```actionscript
Error([message:String])
```

## Parameters

- `message` — Optional diagnostic text. Omission uses the inherited default.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 7 through 8. The implementation is shared by the standalone and DisVM-paired players. FlashVM implementation was introduced in [0.9](../../../flashVM/doc/ERROR_CHECKPOINT.md).

## Example

This example uses the classic AS2 constructor. Running it takes a compiler that lowers the `new` operator.

```actionscript
try {
    throw new Error("Missing configuration");
} catch (err) {
    trace(err.message);
}
```

## See also

[Error.message](Error.message.md) · [Error.name](Error.name.md) · [Error.toString](Error.toString.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Error.html)
