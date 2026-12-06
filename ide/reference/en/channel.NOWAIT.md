# channel.NOWAIT

[Русский](../ru/channel.NOWAIT.md)

Request a single readiness attempt for a channel operation.

## Syntax

```actionscript
channel.NOWAIT:Number = 1
```

## Contract

Pass this flag in the optional mode or flags argument. A busy send on an open bounded local channel returns false. An idle receive returns undefined. The port’s ordinary close and error rules still apply. Use an envelope to disambiguate a queued undefined value.

## Availability

FlashVM extension · local and paired channels use their respective contracts

## Example

```actionscript
var slot = channel.create(1);
trace(slot.send(42, channel.NOWAIT));
trace(slot.recv(channel.NOWAIT));
slot.close();
```

[Provider guide](../../../flashVM/doc/AS_CHANNEL_OPTIONS.md)
