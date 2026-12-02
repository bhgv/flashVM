// Copyright (c) 2026 bhgv
// EN: Preserve local stroke order while asynchronous fitting finishes.
// RU: Сохранять локальный порядок мазков до завершения расчёта контура.


// EN: Keep released vector preview visible until the committed outline arrives.
// RU: Оставить отпущенный предпросмотр до готовности принятого контура.
parkDesktopSVGInk = function(ink) {
    var editor = desktopInkPane._desktopVector;
    ink.clip = desktopInkClip;
    var queued = editor.inkPreview.push(ink);
    var parked = _root.queueDesktopEditorJob(editor,
        ["ink", desktopInkColor, ink.width, desktopInkTool, desktopInkPoints], function(result) {
        ink.committed = true;
        var drawn = _root.applyDesktopSVG(editor, result);
    });
    desktopInkClip = false;
    desktopInkPane = false;
    desktopInkPointer = false;
};
