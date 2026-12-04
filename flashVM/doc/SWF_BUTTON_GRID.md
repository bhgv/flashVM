# SWF buttons and nine-slice scaling

[Русский](SWF_BUTTON_GRID.ru.md) · [Scene controls](SWF_SCENE_CONTROLS.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

The timeline importer builds separate Up, Over, Down and HitTest states from
`DefineButton` and `DefineButton2`. HitTest geometry is independent of the
painted state. Frontmost eligible buttons receive pointer transitions through
[`fvm_movieclip_dispatch_input`](../include/flashvm/clip_actions.h#L93). That lookup respects visibility, authored
ClipDepth masks and ancestor transforms. The player runs conditional AVM1
records in source order in the containing timeline. Key records use
[`fvm_movieclip_dispatch_key_press`](../include/flashvm/clip_actions.h#L106). SWF 8 button records can specify filters
and blending.

The runtime supports the ordinary press, release, release outside and drag
transitions, as well as tracking between `TrackAsMenu` buttons. Placed buttons
share the native display renderer with MovieClip. `DefineButtonCxform` supplies RGB transforms in
record order. `DefineButtonSound` dispatches the nonempty sound slots before
the associated transition actions in the canonical root movie. The host
receives normal sound event ordinals and applies SOUNDINFO through its mixer.
[Event metadata](SWF_SOUND_RESOURCES.md)

From SWF 6, an authored button has a `Button.prototype` that inherits from
`Object.prototype`. Scripts can check `button instanceof Button` and read
its transform, bounds, parent and `getDepth()`. SWF 8 scripts can set
`button.blendMode` using a name such as `"multiply"` or its numeric selector.
The getter returns the name. In SWF 8, `button.filters` takes an array of
filter objects and copies their parameters. Bitmap caching remains open.
[Assign filters](AVM1_DISPLAY_FILTERS.md)

`SetTabIndex` applies to the instance at the named depth and updates the
authored order after a seek. Tab and Shift+Tab navigate the focusable scene.
`tabEnabled`, `tabChildren`, visibility and explicit indices determine
membership. Without an explicit order, authored buttons, input fields and
explicitly enabled clips are ranked by stage position.

`MovieClip.setMask(mask)` clips the target with the filled vector geometry
of a live MovieClip. Moving the source updates the silhouette. A source
assigned as a mask is hidden from ordinary painting. Pass `null` to clear
the relationship. Pointer input and shape hit tests use the masks. Deferred
raster replay uses the same mask layer as direct painting. Bitmap alpha
masking and the full combinations of nested masks remain open.

`DefineScalingGrid` attaches a center rectangle to a sprite or button.
During scaling, the three spans on each axis produce nine independently mapped
regions. The corners retain their natural dimensions while room remains.
When shrinking further, the center collapses before the corners shrink.
Rotation and inherited transforms apply to the sliced result. Direct drawing
and detached raster replay use cropped raster groups for the same regions.
The pointer can map back through the regions when testing buttons.

In SWF 8, an instance can override the authored rectangle by assigning
`scale9Grid` an object with numeric `x`, `y`, `width` and `height` in pixels.
`null` clears the instance grid. Reading the property returns a fresh
`flash.geom.Rectangle` or `null`. Assignment copies the coordinates.
Per-path vector capture and a separate coverage surface report
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) when the grid needs raster composition.

The regression imports authored SWF 4 and 8 buttons and tests transitions,
masked input, key actions, an invalid action offset and graph transfer.
It also checks retained corner sizes and compares direct and replayed pixels
after scaling and rotating the grid. [Regression](../tests/swf_button_grid.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movieclip_dispatch_input` | function | [include/flashvm/clip_actions.h:93](../include/flashvm/clip_actions.h#L93) |
| `fvm_movieclip_dispatch_key_press` | function | [include/flashvm/clip_actions.h:106](../include/flashvm/clip_actions.h#L106) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
