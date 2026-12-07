# LocalConnection

[Русский](../ru/LocalConnection.md)

Exchange named asynchronous messages between movie contexts. A receiver registers a name and a sender addresses one of its methods.

## Syntax

```actionscript
LocalConnection()
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM supports AMF0 messages in SWF 6–8. In addition to contexts sharing a runtime, native Linux hosts can enable same-user process communication.

## Example

```actionscript
var receiver = new LocalConnection();
receiver.updateLabel = function(text) { trace(text); };
receiver.connect("preview");
var sender = new LocalConnection();
sender.send("preview", "updateLabel", "Ready");
```

## See also

[LocalConnection.connect](LocalConnection.connect.md) · [LocalConnection.send](LocalConnection.send.md) · [LocalConnection.close](LocalConnection.close.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html)
