# Microphone.muted

[Русский](../ru/Microphone.muted.md)

Check whether input is unavailable. The onStatus handler can receive Microphone.Unmuted and Microphone.Muted when that state changes.

## Syntax

```actionscript
muted:Boolean
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.muted); }
```

## See also

[Microphone](Microphone.md) · [Microphone.activityLevel](Microphone.activityLevel.md) · [NetStream.attachAudio](NetStream.attachAudio.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#muted)
