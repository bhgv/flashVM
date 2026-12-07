# LocalConnection.close

[Русский](../ru/LocalConnection.close.md)

Unregister the receiver and release its registered name. Future messages need a registered recipient.

## Syntax

```actionscript
close():Void
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM supports AMF0 messages in SWF 6–8. In addition to contexts sharing a runtime, native Linux hosts can enable same-user process communication.

## Example

```actionscript
var receiver = new LocalConnection();
receiver.updateLabel = function(text) { trace(text); };
receiver.connect("preview");
receiver.close();
```

## See also

[LocalConnection](LocalConnection.md) · [LocalConnection.connect](LocalConnection.connect.md) · [LocalConnection.send](LocalConnection.send.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html#close%28%29)
