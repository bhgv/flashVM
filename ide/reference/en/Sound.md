# Sound

[Русский](../ru/Sound.md)

Control an exported sound or an external MP3. Choose a MovieClip target when volume and routing should apply to a particular clip and its audio.

## Syntax

```actionscript
Sound([target:Object])
```

## Parameters

- `target` — Optional MovieClip selecting the sound dictionary and the controlled playback group.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
sound.setVolume(60);
sound.start();
```

## See also

[Sound.attachSound](Sound.attachSound.md) · [Sound.loadSound](Sound.loadSound.md) · [Sound.start](Sound.start.md) · [Sound.stop](Sound.stop.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html)
