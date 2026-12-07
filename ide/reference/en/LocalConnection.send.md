# LocalConnection.send

[Русский](../ru/LocalConnection.send.md)

Queue a method invocation for a named receiver. Arguments are AMF0-copied at send time, with a 40 KiB payload cap in FlashVM.

## Syntax

```actionscript
send(connectionName:String, methodName:String, [...args]):Boolean
```

## Parameters

- `connectionName` — Target name. A domain:name form selects a specific domain.
- `methodName` — Method exposed by the receiver.
- `args` — Optional positional AMF0 values such as strings, arrays or plain objects.

## Result and behavior

A true value indicates queueing. The sender's onStatus reports status or error after routing and admission. Each recipient owns its decoded data.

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

[LocalConnection](LocalConnection.md) · [LocalConnection.connect](LocalConnection.connect.md) · [LocalConnection.domain](LocalConnection.domain.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html#send%28%29)
