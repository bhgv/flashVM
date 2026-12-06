# MovieClip.getSWFVersion

[Русский](../ru/MovieClip.getSWFVersion.md)

Reads the SWF format version associated with a clip.

## Syntax

```actionscript
clip.getSWFVersion():Number
```

## Result and errors

Imported content returns its own SWF header version. Imported images and explicitly unloaded content return −1. An ordinary clip falls back to its retained library or active source profile, or −1 when neither is available.

## Availability

Classic Flash Player 7+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run this in a SWF 8 movie. The child uses the ambient source profile; Output shows `8`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip.getSWFVersion());
```

[MovieClip](MovieClip.md) · [MovieClip.getBytesTotal](MovieClip.getBytesTotal.md) · [MovieClip._url](MovieClip._url.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_CONTENT_INFO.md) · [Implementation](../../../flashVM/src/standard/movieclip_content_methods.cpp#L49) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getSWFVersion%28%29)
