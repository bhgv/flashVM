# MovieClip._url

[Русский](../ru/MovieClip._url.md)

Read the source location of the nearest clip with recorded provenance. A child of a loaded movie can inherit its source.

## Syntax

```actionscript
clip._url:String
```

## Result and errors

The value is read-only. FlashVM can record an absolute file path, a final redirected URL, or a location supplied by an embedding host. Native content with no recorded location gives an empty string.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run this in a file-backed SWF. Output shows the origin inherited from the loaded timeline.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._url);
```

[MovieClip](MovieClip.md) · [MovieClip.getSWFVersion](MovieClip.getSWFVersion.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_NAMED_PROPERTIES.md) · [Implementation](../../../flashVM/src/standard/movieclip_location.cpp#L9) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_url)
