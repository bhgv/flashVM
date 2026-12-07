# NetConnection.addHeader

[Русский](../ru/NetConnection.addHeader.md)

Set a header on subsequent HTTP AMF0 envelopes sent through this connection. The stored value is snapshotted for the envelope.

## Syntax

```actionscript
addHeader(name:String, [mustUnderstand:Boolean], [value:Object]):Void
```

## Parameters

- `name` — Envelope header name. Matches and replaces an existing name case-insensitively.
- `mustUnderstand` — Optional flag indicating that the receiver must process this header. Default true.
- `value` — AMF0 header value, default null.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM supports this header on its HTTP AMF0 profile in SWF 6–8.

## Example

```actionscript
var connection = new NetConnection();
connection.addHeader("Application", false, "example");
```

## See also

[NetConnection.call](NetConnection.call.md) · [NetConnection.connect](NetConnection.connect.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_REMOTING.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#addHeader%28%29)
