# Microphone.setSilenceLevel

[Русский](../ru/Microphone.setSilenceLevel.md)

Adjust when the microphone reports activity changes. onActivity receives true for active capture and false after sufficient quiet.

## Syntax

```actionscript
setSilenceLevel(silenceLevel:Number, [timeOut:Number]):Void
```

## Parameters

- `silenceLevel` — Threshold 0–100 for the gain-adjusted block peak.
- `timeOut` — Optional quiet period in milliseconds. Initial timeout is 2000.

## Result and behavior

Changes activity reporting. PCM timing follows the capture timeline.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { mic.setSilenceLevel(15, 1500); trace(mic.silenceLevel); }
```

## See also

[Microphone](Microphone.md) · [Microphone.silenceLevel](Microphone.silenceLevel.md) · [Microphone.silenceTimeOut](Microphone.silenceTimeOut.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#setSilenceLevel%28%29)
