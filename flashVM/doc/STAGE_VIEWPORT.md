# Classic Stage and the host viewport

[Русский](STAGE_VIEWPORT.ru.md)

`Stage` is the AVM1 object for the movie's presentation area. FlashVM has provided it since 0.2011. The namespace is visible in SWF5 and its native properties and listener methods are visible from SWF6. Both the standalone and DisVM-paired players use the same VM implementation.

[The size properties](../../ide/reference/en/Stage.width.md) use the dimensions authored in the SWF header except in [noScale mode](../../ide/reference/en/Stage.scaleMode.md), when they use the logical pixel dimensions reported by the host. [Stage.onResize](../../ide/reference/en/Stage.onResize.md) runs only in that mode, after the new dimensions are available. The [ActionScript reference](../../ide/reference/en/Stage.md) shows how to listen for changes.

## SDL and IDE windows

SDL reports the size of the client area in window coordinates. The standalone player places the movie using the Stage scale and alignment settings and uses the inverse transform for pointer events. In `noScale` the standalone player renders the visible area at its original scale, including content beyond the authored frame. Native raster targets are limited to 4096 pixels per axis. On Windows the SDL player offers Quality and About FlashVM when the native title bar is right-clicked. `Stage.showMenu = false` leaves About FlashVM available. Menu choices do not consume right clicks in the client area. On Linux and macOS the window manager handles native title-bar clicks.

The paired IDE owns its presentation policy. It receives native resize messages from SDL, computes a new desktop layout in DisVM, and acknowledges the raster dimensions with `hostInput.commitViewport`. The IDE sets `Stage.scaleMode` to `noScale` and `Stage.align` to `TL` when native resizing is enabled. Its ActionScript code can read the SDL client size through Stage before the new raster dimensions are acknowledged. Pane dimensions come from each pane's geometry in the desktop model. This allows panes to resize independently of the size reported by Stage.

## Embedding

Include [flashvm/stage.h](../include/flashvm/stage.h) and link FlashVM. Keep Stage calls on the context owner thread.

- `fvm_stage_set_viewport(context, width, height)` publishes two positive dimensions in logical pixels. The initial call sets the size. Later changes can run ActionScript synchronously. An invalid or recursive call returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Listener errors propagate with the new size already published.
- `fvm_stage_get_layout(context, frame_width, frame_height, viewport_width, viewport_height, &layout)` uses positive logical pixel dimensions. On success it fills offsets, scale factors and the context-menu preference with no allocation or script calls. An invalid argument leaves the output unchanged.

Initialize the viewport before the first frame and update it when the host changes the area. An offscreen host can pass its fixed target size. A host that embeds its own renderer can apply the returned layout at presentation time.

[Rendering quality and background](STAGE_QUALITY.md) · [Host APIs and implementation](../src/standard/stage_avm1.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_stage_get_layout` | function | [include/flashvm/stage.h:68](../include/flashvm/stage.h#L68) |
| `fvm_stage_set_viewport` | function | [include/flashvm/stage.h:44](../include/flashvm/stage.h#L44) |
<!-- source-links:end -->
