# SWF 9 bitmaps, display geometry and timers

**0.3051.** [BitmapsMovie](../tests/fixtures/avm2/demo/BitmapsMovie.as) and [FiltersMovie](../tests/fixtures/avm2/demo/FiltersMovie.as) compile with [native-as3-movie](../../tools/native-as3/README.md). CTest builds SWF 9 and 43 with optimization on and off and checks the trace and pixels of four frames in each runtime mode. The independent Flex corpus remains optional.

[CompareMovie.as](../examples/actionscript/bitmap_compare/CompareMovie.as) checks width precedence, a skipped equal block and a final alpha change. Compare its [trace](../examples/actionscript/bitmap_compare/CompareMovie.trace.txt) with the [native extension contract](FRECALLOBJECTMETHOD.md).

**0.3024 · R55.** [BitmapData and ByteArray pixel exchange through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The getPixels and setPixels methods share the AVM2 ARGB conversion.

[Русский](AVM2_BITMAP_TIMER.ru.md) · [SWF 9 completion plan](SWF9_COMPLETION.md)

AS3 bitmap values use the same pixel storage and retained paints as AVM1. A
script can display a mutable raster, paint shapes with it, or draw into a
separate raster. Geometry queries read the live display tree in logical Stage
pixels. Timed work runs on the VM owner through the player's scheduler.

## BitmapData and Bitmap

| API | Behaviour in this build |
| --- | --- |
| `BitmapData(width, height, transparent = true, fillColor = 0xffffffff)` | Allocates a raster in the current VM. Each dimension is 1–2880 pixels. Colors are ARGB words. `width`, `height`, `transparent` and `rect` are read-only. Invalid dimensions or access after disposal raise ArgumentError #2015. |
| `getPixel`, `getPixel32`, `setPixel`, `setPixel32` | Read or write RGB or ARGB at integer coordinates. The 24-bit setter preserves alpha. A read outside the bitmap returns zero. |
| `getPixels(rect)`, `setPixels(rect, bytes)` | Transfer ARGB words between a clipped rectangle and ByteArray in row order. |
| `colorTransform(rect, transform)` | Apply the RGBA multipliers and offsets of a `flash.geom.ColorTransform` to the clipped rectangle. |
| `paletteMap(source, sourceRect, destPoint, red = null, green = null, blue = null, alpha = null)` | Replace clipped pixels with the sum of four ARGB table entries. The table arguments are Arrays. |
| `clone`, `dispose` | Clone copies pixels into independent storage. Dispose releases the pixels and invalidates subsequent reads and writes. |
| `fillRect`, `copyPixels`, `copyChannel`, `scroll`, `floodFill` | Operate on the destination bitmap. The native region code clips the rectangle to both rasters as applicable. `copyPixels` supports an optional alpha bitmap, alpha origin and merge flag. |
| `getColorBoundsRect`, `threshold`, `merge`, `noise` | Find bounds of a masked color, write pixels according to an unsigned masked comparison, mix individual channels, or fill with seeded noise. |
| `draw(source, matrix, colorTransform, blendMode, clipRect, smoothing)` | Draws a bitmap or display node into the receiver. The last five arguments are optional. A supplied AS3 Matrix is converted before the shared renderer reads it. For a display source, `alpha` masks the destination and `erase` removes its alpha, with Flash-compatible RGB rounding. For a `BitmapData` source those modes leave the destination pixels unchanged. [Reference traces and frames](SWF9_COMPLETION.md#reference-sources-rebuilt-as-swf-9) |
| `Bitmap(bitmapData = null, pixelSnapping = "auto", smoothing = false)` | A display node with writable `bitmapData`, `smoothing` and `pixelSnapping`. The latter accepts `PixelSnapping.AUTO`, `ALWAYS` and `NEVER`. A null bitmap clears the drawing. |
| `Graphics.beginBitmapFill(bitmap, matrix = null, repeat = true, smooth = false)` | The current fill retains the source pixels. The transform maps image coordinates into the shape. `repeat` tiles the source and `smooth` controls image sampling. |

`BitmapData` and display objects can be passed as `IBitmapDrawable`. A `Bitmap`
and a shape with a bitmap fill can share the same source. Pixel writes request
presentation. A source change on one `Bitmap` replaces its retained image
path and leaves other consumers with their existing source.

BitmapData locking and additional methods, Bitmap subclasses from
`SymbolClass`, image Loader support and native AS3 text and media are open.
[Value bindings](../src/avm2/bitmap_values.cpp) ·
[Display binding](../src/avm2/bitmap_display.cpp) ·
[Graphics](../src/avm2/graphics.cpp) ·
[Native raster storage](../src/standard/bitmap_state.hpp)

### Color transforms

`new ColorTransform()` defaults to four multipliers of one and four offsets
of zero. The instance exposes the eight RGBA fields, `color`, `concat()` and
`toString()`. Setting `color` writes the RGB offsets and zeros the RGB
multipliers. `BitmapData.colorTransform` rounds the rectangle edges, clips to
the raster and applies fixed-point channel math with premultiplied byte
rounding. It preserves opacity on opaque bitmaps.
[Native pixel operation](../src/avm2/bitmap_color.cpp) · [Source checks](../tests/fixtures/avm2/demo/BitmapsMovie.as)

### Palette mapping

`BitmapData.paletteMap` clips source and destination together and copies the
eligible source pixels before it writes. The source can be the receiver.
Each supplied Array contributes a word indexed by the corresponding source
channel. The words are added modulo 2³². A null Array preserves its channel.
Each Array is read in index order up to the smaller of 256 and its length
at the start of that channel. A hole can read an indexed inherited value.
A missing entry contributes zero. The VM converts entries to `uint` before
borrowing pixels. A conversion exception stops the write. The work budget
covers conversion and the clipped raster. On success the method returns void
and pixel writes request presentation.

An opaque destination forces alpha to 255. A transparent destination rounds
RGB through Flash's premultiplied byte representation. A null required
argument raises TypeError #2007. A disposed source or destination raises
ArgumentError #2015. [Palette implementation](../src/avm2/bitmap_palette.cpp) ·
[AS3 regression](../tests/fixtures/avm2/demo/PaletteMovie.as) ·
[AVM1 palette reference](BITMAP_PALETTE_MAP.md)

### ByteArray pixel transfer

`getPixels(rect)` copies the intersection with the bitmap to a new
big-endian ByteArray. Its position equals its length. Set position to
zero before reading or copying those bytes. A rectangle with no covered
pixels returns an empty buffer.

`setPixels(rect, bytes)` reads unsigned ARGB words in the buffer's current
endian order and advances its cursor by four bytes per copied pixel.
It preserves opacity on opaque bitmaps. If the buffer ends early, the
complete prefix remains visible and the method raises EOFError #2030.
An incomplete word remains unread. The renderer and `getPixel32` use the
same straight RGBA pixels. Bulk writes round RGB through Flash Player's premultiplied byte representation.
Other pixel writers still use their existing rounding rules.
[Native transfer](../src/avm2/bitmap_bytes.cpp) · [Source checks](../tests/fixtures/avm2/demo/BitmapsMovie.as)

### Bitmap comparison

`compare(otherBitmapData)` returns `-3` for different widths, `-4` for
different heights with matching widths, or `0` when all pixels match.
For equal dimensions and different pixels it returns a new transparent
BitmapData. Equal pixels in the result are transparent. RGB differences
use opaque pixels with each channel subtracted modulo 256. An alpha-only
difference uses white with the alpha channels subtracted modulo 256.
Both inputs remain readable and unchanged. Null raises TypeError #2007
and a disposed bitmap raises ArgumentError #2015.
[Comparison implementation](../src/avm2/bitmap_compare.cpp) · [Source checks](../tests/fixtures/avm2/demo/BitmapsMovie.as)

### Alpha hit testing

`hitTest(firstPoint, firstAlphaThreshold, secondObject, secondBitmapDataPoint = null,
secondAlphaThreshold = 1)` checks integer pixel overlap in the coordinate space
of the supplied origins. The second object can be a Point, Rectangle, Bitmap,
or BitmapData. A second bitmap requires its origin. Thresholds are unsigned
and capped at 255. A point test requires alpha of at least one, even with a
zero threshold. A zero threshold includes fully transparent pixels in rectangle
and bitmap tests. A disposed receiver returns false. A disposed comparison
bitmap raises ArgumentError #2015. The call reads pixels and does not request
presentation. [Native scan](../src/avm2/bitmap_hit.cpp) · [Source checks](../tests/fixtures/avm2/demo/BitmapsMovie.as)

## Filters

`BlurFilter(blurX = 4, blurY = 4, quality = 1)` stores radii in pixels and
the pass count. `ColorMatrixFilter(matrix = null)` uses twenty RGBA
coefficients. The default matrix is the identity.

The other Player 9 constructors are `DropShadowFilter`, `GlowFilter`,
`BevelFilter`, `GradientGlowFilter`, `GradientBevelFilter`,
`ConvolutionFilter` and `DisplacementMapFilter`. Each reads and writes
the properties declared by its constructor. `clone()` copies filter
parameters. The displacement map retains its source `BitmapData`.
`BitmapFilterQuality`, `BitmapFilterType` and `DisplacementMapFilterMode`
expose their option constants.

Assigning `DisplayObject.filters` copies the list and its parameters into
native scene data. Reading it returns a separate `Array` of filter copies.
`cacheAsBitmap` reports true with active filters. Assigning `[]` or `null`
clears filters and restores the explicit cache setting.
`BitmapData.applyFilter(source, sourceRect, destPoint, filter)` writes the
filtered region into the destination bitmap. `generateFilterRect(sourceRect,
filter)` returns the bounds of the result.
[Bindings](../src/avm2/filters.cpp) · [Scene storage](../src/standard/clip_filters.cpp) · [Pixel test](../tests/avm2_bitmaps.cpp)

## Geometry

`DisplayObject.transform` and `new Transform(displayObject)` bind to a native
display node. A `Transform` retains its target and observes later changes to
it. Reading `matrix` or `colorTransform` creates an independent snapshot.
Assigning either property copies the new coefficients and requests presentation.
A null assignment raises TypeError #2007. Assigning a `Transform` to another
display node copies both local transforms in one operation.

`concatenatedMatrix` and `concatenatedColorTransform` include the ancestors.
`pixelBounds` rounds the world-space bounds outward to whole pixels, including
strokes. The three properties are read-only. Stage-specific quality scaling
and detached-tree coordinates across Flash Player modes remain open.
[Native binding](../src/avm2/display_transform.cpp) · [Source checks](../tests/fixtures/avm2/demo/TransformMovie.as)

`localToGlobal(point)` and `globalToLocal(point)` return a fresh `Point`. They
use the native world matrix and its inverse. A singular inverse yields NaN
coordinates. `getBounds(target)` includes strokes and `getRect(target)`
excludes them. Both return a fresh `Rectangle` in the target's coordinate space.
`hitTestPoint(x, y, shapeFlag = false)` uses Stage coordinates. It checks bounds
by default and uses the masked painted shape when the flag is true.
`hitTestObject(other)` compares the two world-space bounding boxes.

`Point` supports `x`, `y`, `length`, `clone`, `add`, `subtract`, `equals`,
`normalize`, `offset` and `toString`. Its static `distance` returns the
distance between two points. `interpolate(first, second, factor)` returns
a fresh point, with factors one and zero selecting the coordinates of the
first and second inputs respectively. `polar(length, angle)` returns a
fresh Cartesian point using radians. Direct, computed and extracted
methods share the same type checks.

`Rectangle` supports its dimensions, edges and corners, `clone`,
containment (including `containsRect`), intersection, union, and the empty
rectangle operations. `inflatePoint(point)` changes the bounds by the two
coordinates around the existing center. `offsetPoint(point)` translates
the rectangle by those coordinates. Both operate on the receiver, as do
`inflate` and `offset`.
In v0.2235 Rectangle queries honor unordered comparisons and half-open
bounds. `intersection` and `intersects` can return early on an empty
receiver without reading the argument. Matrices use Player 9 rotation
and scaling order. Point, Rectangle, Matrix and ColorTransform use
their native string representation during String conversion.
[Edge cases](../tests/fixtures/avm2/demo/GeometryEdgesMovie.as) ·
[Transform](../tests/fixtures/avm2/demo/TransformMovie.as)

[Geometry queries](../src/avm2/display_geometry.cpp) ·
[Point and Rectangle binding](../src/avm2/bitmap_values.cpp) ·
[Geometry replay](../tests/fixtures/avm2/demo/GeometryMethodsMovie.as)

## Timer and deferred callbacks

- `new Timer(delay, repeatCount = 0)` takes milliseconds. Use a finite,
  nonnegative delay and a nonnegative integer repeat count. Zero repeats
  means indefinite delivery. `delay` and `repeatCount` are writable.
  `running` and `currentCount` are read-only.
- `start()` begins delivery. `stop()` cancels the registration and keeps its
  count. `reset()` also zeros the count. Changing a running timer's delay
  starts a fresh interval. The scheduler uses a minimum interval of 1 ms.
- `TimerEvent.TIMER` arrives after each count increment.
  `TimerEvent.TIMER_COMPLETE` arrives after the last tick of a finite run if
  the listener leaves that run active. Both use EventDispatcher listeners.
  `updateAfterEvent()` requests a redraw from the host.
- `setTimeout(callback, delay, ...args)` and
  `setInterval(callback, delay, ...args)` retain the callable and arguments.
  They return a context-local `uint` id, accepted by `clearTimeout(id)` and
  `clearInterval(id)`. The queue supports up to 1024 pending calls and 256
  retained callback arguments per call. `getTimer()` reads elapsed context
  time as signed 32-bit milliseconds.

The player polls on the owner thread. An embedded host uses
[`fvm_timers_next_delay`](../include/flashvm/timers.h#L34) for a wakeup hint and [`fvm_timers_poll`](../include/flashvm/timers.h#L22) for delivery.
An active registration delivers at most one tick per poll. The scheduler
checks the current registration before delivery, so a preceding handler
can cancel or reschedule a later callback in the same poll.
[Timer binding](../src/avm2/timer.cpp) ·
[Utility binding](../src/avm2/timer_utility.cpp) ·
[Owner poll](../src/standard/timer_poll.cpp)

[Build and run the test movies](../tests/fixtures/avm2/README.md#bitmaps-and-timers)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_timers_next_delay` | function | [include/flashvm/timers.h:34](../include/flashvm/timers.h#L34) |
| `fvm_timers_poll` | function | [include/flashvm/timers.h:22](../include/flashvm/timers.h#L22) |
<!-- source-links:end -->
