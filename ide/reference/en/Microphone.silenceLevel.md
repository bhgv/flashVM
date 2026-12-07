# Microphone.silenceLevel

[Русский](../ru/Microphone.silenceLevel.md)

Read the activity threshold on a 0–100 scale. The default is 10.

## Syntax

```actionscript
silenceLevel:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.silenceLevel); }
```

## See also

[Microphone](Microphone.md) · [Microphone.setSilenceLevel](Microphone.setSilenceLevel.md) · [Microphone.activityLevel](Microphone.activityLevel.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#silenceLevel)
