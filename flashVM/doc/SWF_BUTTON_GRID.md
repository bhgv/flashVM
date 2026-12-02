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
use native MovieClip objects. The dedicated Button class, button sounds and
`DefineButtonCxform` require further implementation.

`DefineScalingGrid` attaches a center rectangle to a sprite or button.
During scaling, the three spans on each axis produce nine independently mapped
regions. The corners retain their natural dimensions while room remains.
When shrinking further, the center collapses before the corners shrink.
Rotation and inherited transforms apply to the sliced result. Direct drawing
and detached raster replay use cropped raster groups for the same regions.
The pointer can map back through the regions when testing buttons.

In SWF 8, an instance can override the authored rectangle by assigning
`scale9Grid` an object with numeric `x`, `y`, `width` and `height` in pixels.
`null` clears the instance grid. An authored rectangle has no synthesized
ActionScript getter yet. Vector capture and a separate coverage surface report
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
