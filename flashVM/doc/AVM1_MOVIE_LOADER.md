# Load a clip with MovieClipLoader

[Русский](AVM1_MOVIE_LOADER.ru.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md) · [XML and forms](AVM1_XML_DATA.md)

In SWF 7 and 8, `MovieClipLoader` loads a resource into a live MovieClip.
The loader provides events so a timeline can update a progress indicator
and interact with the new content after its first frame runs.

## Load a child SWF

Put a SWF named `child.swf` beside the parent file. Give the child at least
one frame. Place this ActionScript on the parent timeline.

```actionscript
var target = this.createEmptyMovieClip("preview", this.getNextHighestDepth());
this.createTextField("loadStatus", this.getNextHighestDepth(), 8, 8, 220, 24);
this.loadStatus.background = true;
var loader = new MovieClipLoader();
var listener = {};
listener.onLoadProgress = function(clip, loaded, total) {
    clip._parent.loadStatus.text = loaded + " / " + total;
};
listener.onLoadInit = function(clip) {
    clip._parent.loadStatus.text = clip._name + " initialized";
};
listener.onLoadError = function(clip, code, httpStatus) {
    clip._parent.loadStatus.text = code;
};
loader.addListener(listener);
if (!loader.loadClip("child.swf", target)) {
    this.loadStatus.text = "Request declined";
}
```

Run `flashvm_player --loads 4 parent.swf`. The text field above the loaded
clip shows progress and displays `preview initialized` when the first frame
runs. A true return from `loadClip()` confirms
the queue accepted it. The listener receives the target itself, which keeps
its identity when the resource replaces its content.

URL query fields become strings on the loaded clip. For example,
`child.swf?label=First+clip` sets `target.label` to `First clip` before
`onLoadComplete` and the first frame. Pack spaces as plus characters or
percent-encode them as part of the URL.

`onLoadStart(clip)` reports the start of processing.
`onLoadProgress(clip, loaded, total)` reports bytes. The desktop provider
reports a total of zero until it knows the final size. The loader's
`getProgress(clip)` returns a fresh object with `bytesLoaded` and
`bytesTotal`. `onLoadComplete(clip, httpStatus)` follows installation.
`onLoadInit(clip)` runs after the first frame and its newly advanced children.
A transfer or import failure produces `onLoadError(clip, code, httpStatus)`.
SWF 8 receives the response status from the built-in HTTP providers.
Zero denotes a local load or an unavailable status. A listener can also be
the loader itself.

Call `loader.unloadClip(target)` to clear the target and cancel its pending
load. Call `loader.removeListener(listener)` when the listener is no longer
needed. A MovieClip instance, a path relative to the calling scope or level
number selects the target.

## Load a numbered level

Pass a nonnegative integer to select a stage level. For example,
`loader.loadClip("overlay.swf", 7)` loads `_level7`. The current frame can
continue while the request is queued. The new level is available when
`onLoadStart` runs. The callbacks and `getProgress(7)` report the same level
used by the loaded movie. In that movie, `_root` is the level itself and
`_parent` is undefined. Higher numbers draw over lower numbers and each level
advances its own timeline at the stage frame rate.

Using a string such as `"_level7"` as the load target selects level navigation
without MovieClipLoader callbacks. Use `unloadClip(7)` or
`unloadClip("_level7")` to remove that level. Other levels keep their content.
The loader's numeric target works independently of the legacy numbered
`loadMovieNum()` entry point.
[ActionScript 2.0 reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClipLoader.html)

## Desktop and embedded providers

The desktop resolves relative URLs against the source movie and uses its
resource load budget. A build with a background provider can use
`--async-loads` for HTTP. Threads fetch bytes while the owner thread
installs content and delivers callbacks between VM actions. The build's
image decoders determine which image resources it can load.

An embedder can [register a queue sink](FVM_AVM1_SET_MOVIE_REQUEST.md) and
[deliver load events](FVM_AVM1_MOVIE_LOAD_EVENT.md). The host owns transfer
lifetime and cancellation. The desktop provider and the public host bridge
are the supported entry points.

[Runtime class](../src/standard/movie_loader.cpp) · [Desktop regression](../frontend/tests/movie_loader_class.py)
