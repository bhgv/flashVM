# Microphone.names

[Русский](../ru/Microphone.names.md)

Read the host's granted capture source labels. FlashVM returns a one-element array when granted and an empty array otherwise.

## Syntax

```actionscript
names:Array
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
trace(Microphone.names.length);
```

## See also

[Microphone](Microphone.md) · [Microphone.get](Microphone.get.md) · [Microphone.name](Microphone.name.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#names)
