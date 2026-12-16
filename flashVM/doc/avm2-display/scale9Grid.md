# DisplayObject.scale9Grid

[Русский](scale9Grid.ru.md) · [AVM2 display list](README.md) · [SWF scaling grids](../SWF_BUTTON_GRID.md)

`scale9Grid:Rectangle` reads or changes the center rectangle of a display
object's nine-slice grid. Coordinates are in the object's local pixels.
With a grid in effect, the renderer stretches the middle spans to fit the
object's scale while preserving the outer spans when space permits. Shape
hit testing uses the same slice mapping.

The initial value comes from the symbol's `DefineScalingGrid` tag when present.
The setter accepts a `Rectangle` and copies its coordinates. The getter returns
a fresh `Rectangle` on each read. Assign `null` to restore ordinary scaling,
including on an object with an authored grid. Reads on `Stage` return
`null`. Writes on `Stage` raise `IllegalOperationError` 2071. An incompatible
value raises `TypeError` 1034. Nonfinite coordinates raise `ArgumentError`
2004 before the existing grid changes.
[Display dispatch](../../src/avm2/display.cpp#L103) · [Grid getter](../../src/standard/movieclip_scale_grid.cpp#L263) · [Grid setter](../../src/standard/movieclip_scale_grid.cpp#L295)

The visual behavior follows the native nine-slice renderer. The regression
covers vector artwork with an instance grid. Rotation, text, gradients and
other combinations need separate Flash Player comparisons.
[ActionScript reference](https://airsdk.dev/reference/actionscript/3.0/flash/display/DisplayObject.html#scale9Grid)

Build the [SWF 9 playback fixtures](../SWF9_COMPLETION.md#source-built-playback-corpus)
and run `ctest -R '^flashvm_swf9_ScaleGrid'`. The two Flex build variants
check copies, hit geometry, errors and clearing the grid in both execution
modes. With AGG or Cairo the corpus also checks corner pixels through
`BitmapData.draw`.
[Geometry fixture](../../tests/fixtures/avm2/demo/ScaleGridMovie.as) · [Pixel fixture](../../tests/fixtures/avm2/demo/ScaleGridPixelsMovie.as)
