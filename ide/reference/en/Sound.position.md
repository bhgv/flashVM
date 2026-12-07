# Sound.position

[Русский](../ru/Sound.position.md)

Read the current source playback position in milliseconds. FlashVM producer position can lead actual device output.

## Syntax

```actionscript
position:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
sound.start();
trace(sound.position);
```

## See also

[Sound](Sound.md) · [Sound.duration](Sound.duration.md) · [Sound.start](Sound.start.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#position)
