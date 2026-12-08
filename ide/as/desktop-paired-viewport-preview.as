// Copyright (c) 2026 bhgv
// EN: Present the native viewport immediately using already available window contents.
// RU: Сразу показать новый размер холста по уже доступному содержимому окон.


// EN: Apply a bounded canvas extent and keep the work area and right rail in place.
// RU: Применить ограниченный размер холста и разместить фон и правую панель.
function previewDesktopViewport(width, height) {
    var resized = hostInput.commitViewport(width, height);
    var stage = desktopFront.getInstanceAtDepth(1);
    var background = stage.item10;
    background._xscale = width * 100 / desktopFrontWidth;
    background._yscale = height * 100 / desktopFrontHeight;
    var right = desktopFront.getInstanceAtDepth(4);
    right._x = width - 60;
    var palettes = _root.resizeDesktopScenePalettes(width, height);
    var attachedSource = _root.bindDesktopAttachedSource(width, height);
    var editableSources = _root.bindDesktopDebugEdits(width, height);
    var notes = _root.bindDesktopFloatingNotes(width, height);
}
