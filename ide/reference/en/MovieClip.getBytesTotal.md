# MovieClip.getBytesTotal

[Русский](../ru/MovieClip.getBytesTotal.md)

Read the byte size of the clip's committed external content.

## Syntax

```actionscript
clip.getBytesTotal():Number
```

## Result and errors

Returns uncompressed SWF bytes, encoded image bytes, zero after an explicit unload, or undefined when there is no recorded source size. Because FlashVM commits complete imports, loaded equals total; code can monitor pending requests through the movie loader.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. An empty child has no external content. Run the same query after loading a movie to get its byte count. The trace shows `undefined`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip.getBytesTotal());
```

[MovieClip](MovieClip.md) · [MovieClip.getBytesLoaded](MovieClip.getBytesLoaded.md) · [MovieClip.getSWFVersion](MovieClip.getSWFVersion.md) · [MovieClip._url](MovieClip._url.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_CONTENT_INFO.md) · [Implementation](../../../flashVM/src/standard/movieclip_content_methods.cpp#L42) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getBytesTotal%28%29)
