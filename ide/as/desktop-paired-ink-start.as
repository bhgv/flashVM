// Copyright (c) 2026 bhgv
// EN: Own the active stroke's viewport, brush style and source fence.
// RU: Удерживать область просмотра, стиль и ревизию активного штриха.


// EN: Capture from the displayed pane, using copied window pixels and page units.
// RU: Начать штрих в показанной панели по скопированным пикселям и единицам страницы.
function startDesktopInk() {
    desktopInkConsumed = true;
    desktopInkSlot = desktopPointerId;
    desktopInkTicket = desktopFrontTicket;
    desktopInkRevision = desktopInkStyle.substr(0, 8);
    desktopInkDownX = Math.floor(desktopPointerX);
    desktopInkDownY = Math.floor(desktopPointerY);
    desktopInkSamples = [];
    desktopInkCount = 0;
    desktopInkStartTime = desktopPointerTime;
    desktopInkElapsed = 0;
    desktopInkPane = desktopPointerPane;
    desktopInkCamera = desktopPointerCamera;
    desktopInkViewport = desktopPointerPane.getInstanceAtDepth(8);
    var depth = desktopPointerPane.getNextHighestDepth();
    desktopInkClip = desktopPointerPane.createEmptyMovieClip("localInk" + depth, depth);
    desktopInkClip._x = desktopInkViewport._x;
    desktopInkClip._y = desktopInkViewport._y;
    desktopInkColor = ("0x" + desktopInkStyle.substr(8, 8)) * 1;
    desktopInkWidth = ("0x" + desktopInkStyle.substr(16, 8)) * desktopPointerScale;
    desktopInkWidth = Math.max(1, desktopInkWidth);
    desktopInkRight = desktopVectorPointerScale * 1000;
    desktopInkBottom = desktopVectorPointerScale * 600;
    var editor = desktopInkPane._desktopVector;
    if (editor) {
        desktopInkRight = editor.drawWidth;
        desktopInkBottom = editor.drawHeight;
    }
    // EN/RU: Screen transform frozen for this contact / Экранное преобразование на время контакта.
    desktopInkOrigin = [];
    desktopInkOrigin.x = 0;
    desktopInkOrigin.y = 0;
    var unit = [];
    unit.x = 1;
    unit.y = 1;
    var mapped = desktopInkClip.localToGlobal(desktopInkOrigin);
    var mappedUnit = desktopInkClip.localToGlobal(unit);
    desktopInkScale = unit.x - desktopInkOrigin.x;
    desktopInkNative = !!editor && desktopInkTool == 1 && desktopInkScale > 0 &&
        Math.abs(desktopInkScale - (unit.y - desktopInkOrigin.y)) < 0.0001;
    desktopInkSweep = desktopPresentation + 1;
    desktopInkSampled = _root.appendDesktopInkSample();
    desktopInkPainted = _root.paintDesktopInkSample();
}
