# Button.setMask

[Русский](../ru/Button.setMask.md)

Clip an authored Button to the silhouette of a live clip. FlashVM shares the mask implementation with [MovieClip.setMask](MovieClip.setMask.md). Hit testing uses the applied mask.

## Syntax

```actionscript
button.setMask(mask:Object):Void
```

## Parameters

- `mask` — Live clip in the same FlashVM context, or a target path that resolves to such a clip. Pass `null` to remove the mask. The source supplies filled geometry and is hidden from ordinary painting while assigned.

## Result and errors

Returns no value. A cycle or using an ancestor of the button leaves the old mask unchanged. Assigning the same source to another target detaches it from the previous one. Moving the source moves the visible and interactive portion of the button.

## Availability

FlashVM extension on Button in SWF 6–8. Classic AS2 defines the corresponding operation on MovieClip. Use the standalone or paired player with a raster backend. DisVM is optional. [SWF 8 raster masks](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md)

## Example

Give the authored Button the instance name `playButton` and a filled MovieClip the name `buttonWindow`. Run the scene to check that the visible and clickable button area follows the mask. Call the second function to restore the full button.

```actionscript
playButton.setMask(buttonWindow);
function showEntireButton() {
    playButton.setMask(null);
}
```

[Provider guide](../../../flashVM/doc/SWF_BUTTON_GRID.md)
