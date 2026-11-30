// Copyright (c) 2026 bhgv
// EN: Raise the actual MovieClip on the ActionScript scene owner.
// RU: Поднять сам MovieClip в контексте владельца сцены ActionScript.


// EN: Raise pane above siblings. Publish a visual revision for an immediate press.
// RU: Поднять pane над соседями. При нажатии опубликовать визуальную ревизию.
function raiseDesktopWindow(pane, publish) {
    var depth = pane._parent.getNextHighestDepth();
    if (depth - pane.getDepth() - 1) {
        var raised = pane.swapDepths(depth);
        if (publish) {
            desktopPresentation = desktopPresentation + 1;
            var published = hostInput.publishFrame(desktopPresentation, true);
        }
    }
}
