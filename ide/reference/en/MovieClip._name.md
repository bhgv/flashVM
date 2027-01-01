# MovieClip._name

[Русский](../ru/MovieClip._name.md)

The instance name assigned in the timeline or by its creation method. Read it when building labels or reporting a selected object.

## Syntax

```actionscript
clip._name:String
```

## Result and errors

Assign a unique name when creating templates or children; code holding an instance can use its reference even as display names change.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `panel`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._name);
```

[MovieClip](MovieClip.md) · [MovieClip._target](MovieClip._target.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [Implementation](../../../flashVM/src/standard/movieclip_factory.inc#L296) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_name)
