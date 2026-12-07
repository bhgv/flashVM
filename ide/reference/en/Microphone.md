# Microphone

[Русский](../ru/Microphone.md)

Select an authorized audio capture source. Monitor its activity or attach it to a live NetStream to publish mono PCM.

## Syntax

```actionscript
Microphone
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get();
if (mic) { mic.setRate(22); mic.setGain(50); trace(mic.name); }
```

## See also

[Microphone.get](Microphone.get.md) · [Microphone.setRate](Microphone.setRate.md) · [Microphone.setGain](Microphone.setGain.md) · [NetStream.attachAudio](NetStream.attachAudio.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html)
