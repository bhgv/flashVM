# Microphone.get

[Русский](../ru/Microphone.get.md)

Return the granted capture object. Without a grant or with an unavailable index, return null.

## Syntax

```actionscript
get([index:Number]):Microphone
```

## Parameters

- `index` — Optional device index. FlashVM has one granted slot at index 0. Omit the argument to select it.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes a single explicitly granted capture source in SWF 6–8. Live desktop RTMP publication requires an enabled RTMP session provider and a device grant.

## Example

Grant an input in the host. Enumeration and property reads can be done without publishing a stream.

```actionscript
var mic = Microphone.get(0);
if (mic) { trace(mic.name); }
```

## See also

[Microphone](Microphone.md) · [Microphone.names](Microphone.names.md) · [Microphone.index](Microphone.index.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_MICROPHONE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#get%28%29)
