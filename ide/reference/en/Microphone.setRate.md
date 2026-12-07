# Microphone.setRate

[Русский](../ru/Microphone.setRate.md)

Request a PCM capture rate represented by a legacy kilohertz code. FlashVM maps the request to a supported FLV rate.

## Syntax

```actionscript
setRate(rate:Number):Void
```

## Parameters

- `rate` — Kilohertz request. Use 5, 11, 22 or 44 for the defined modes. A request of 8 selects 11.025 kHz.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { mic.setRate(22); trace(mic.rate); }
```

## See also

[Microphone](Microphone.md) · [Microphone.rate](Microphone.rate.md) · [NetStream.attachAudio](NetStream.attachAudio.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#setRate%28%29)
