# Microphone.rate

[Русский](../ru/Microphone.rate.md)

Read the selected legacy kilohertz code. Values 5, 11, 22 and 44 represent 5.512, 11.025, 22.05 and 44.1 kHz.

## Syntax

```actionscript
rate:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.rate); }
```

## See also

[Microphone](Microphone.md) · [Microphone.setRate](Microphone.setRate.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#rate)
