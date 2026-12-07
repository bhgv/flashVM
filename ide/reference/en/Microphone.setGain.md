# Microphone.setGain

[Русский](../ru/Microphone.setGain.md)

Set gain before samples are saturated to signed 16-bit PCM.

## Syntax

```actionscript
setGain(gain:Number):Void
```

## Parameters

- `gain` — Level on a 0–100 scale. The neutral point is 50.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { mic.setGain(50); trace(mic.gain); }
```

## See also

[Microphone](Microphone.md) · [Microphone.gain](Microphone.gain.md) · [Microphone.activityLevel](Microphone.activityLevel.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#setGain%28%29)
