# Microphone.gain

[Русский](../ru/Microphone.gain.md)

Read the current gain selector. At its neutral value of 50 the samples retain their input amplitude.

## Syntax

```actionscript
gain:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.gain); }
```

## See also

[Microphone](Microphone.md) · [Microphone.setGain](Microphone.setGain.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#gain)
