# MovieClip.isPlaying and cubic GraphicsPath (FP11.0 / SWF13)

[Русский](AVM2_TIMELINE_PATHS.ru.md) · [Tutorial](../examples/actionscript/swf13_timeline_paths/README.md)

## Local timeline observation

`MovieClip.isPlaying:Boolean` is read-only. It reports the native local
play flag, not wall-clock frame changes or host/session suspension. Explicit
`play()`, `stop()`, `gotoAndPlay()` and `gotoAndStop()` change the same
state seen by the interpreter, JIT and host. It is not a property of Sprite
or Stage. A parent stopping its own timeline does not stop its child.

The getter uses the existing public C ABI
[`fvm_movieclip_get_playback_info`](../include/flashvm/movieclip.h#L105)
without allocating or calling guest getters. The initial/single-frame
behavior is that of FlashVM's native play flag; a differential test against
Adobe's original player remains open.

## Cubic GraphicsPath

`GraphicsPath.cubicCurveTo(controlX1:Number, controlY1:Number,
controlX2:Number, controlY2:Number, anchorX:Number, anchorY:Number):void`
appends command `GraphicsPathCommand.CUBIC_CURVE_TO` (6) and six coordinates
to the existing live vectors, or creates the missing vectors on demand.
The shared C path validation and append functions preserve vector identity
and reject invalid coordinates or fixed vectors without a partial append.
The resulting path is accepted by the existing drawPath pipeline.

```actionscript
var path:GraphicsPath = new GraphicsPath();
path.moveTo(10, 10);
path.cubicCurveTo(10, 90, 90, 90, 90, 10);
path.lineTo(10, 10);
graphics.beginFill(0x5080C0);
graphics.drawPath(path.commands, path.data);
graphics.endFill();
```

All three new traits use the effective caller profile: FP11.0 in SWF13.
They are fixed and non-enumerable. Older profiles retain the existing
GraphicsPath methods but do not expose these new names. The C path ABI
still takes an explicit container version; historical admission of all
direct Graphics methods and raw vector consumers is a separate audit.

See [MovieClip](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display/MovieClip.html)
and [GraphicsPath](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display/GraphicsPath.html)
for historical API context. The tests use source-only ASC fixtures; they
are not a complete differential suite against Adobe or a GPU benchmark.
See also: [stopAllMovieClips](AVM2_STOP_ALL_MOVIE_CLIPS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movieclip_get_playback_info` | function | [include/flashvm/movieclip.h:105](../include/flashvm/movieclip.h#L105) |
<!-- source-links:end -->
