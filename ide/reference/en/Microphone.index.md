# Microphone.index

[Русский](../ru/Microphone.index.md)

Read the index of the granted microphone. The current FlashVM host grant occupies slot zero.

## Syntax

```actionscript
index:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.index); }
```

## See also

[Microphone](Microphone.md) · [Microphone.get](Microphone.get.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#index)
