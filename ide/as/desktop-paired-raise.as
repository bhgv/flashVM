// Copyright (c) 2026 bhgv
// EN: Raise the actual MovieClip on the ActionScript scene owner.
// RU: Поднять сам MovieClip в контексте владельца сцены ActionScript.


// EN: Move the pane or MDI root above its siblings and publish a visual revision.
// RU: Поднять панель или корень MDI над соседями и опубликовать ревизию отображения.
function raiseDesktopWindow(pane) {
    var depth = pane._parent.getNextHighestDepth();
    if (depth - pane.getDepth() - 1) {
        var raised = pane.swapDepths(depth);
        desktopPresentation = desktopPresentation + 1;
        var published = hostInput.publishFrame(desktopPresentation, true);
    }
}
