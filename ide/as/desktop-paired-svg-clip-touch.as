// Copyright (c) 2026 bhgv
// EN: Turn a stationary finger hold on the SVG page into a local context menu.
// RU: Открывать локальное контекстное меню при неподвижном удержании пальца на листе.


// EN: Retire a pending hold before a move, release or pane replacement.
// RU: Снять ожидание удержания при движении, отпускании или замене панели.
cancelDesktopClipHold = function() {
    var hold = desktopClipHold;
    desktopClipHold = false;
    if (hold) {
        var cleared = clearTimeout(hold.timer);
    }
};


// EN: Check a copied pointer event before any provisional brush capture sees it.
// RU: Проверить скопированное событие до передачи предварительному захвату кисти.
observeDesktopClipHold = function(kind, code, phase, x, y) {
    var hold = desktopClipHold;
    if (hold) {
        var mouse = !(kind - 2) * !(code - 1);
        var far = Math.max(0, Math.abs(x - hold.x) + Math.abs(y - hold.y) - 7);
        if (mouse * (!(phase - 3) + far) + !(kind - 8) * !(code - 6) + !(kind - 5)) {
            var canceled = _root.cancelDesktopClipHold();
        }
    }
};


// EN: Arm a local timer only for a single-finger press on this SVG page.
// RU: Запустить локальный таймер только для нажатия одним пальцем на листе.
holdDesktopClipPage = function(editor, x, y) {
    var cleared = _root.cancelDesktopClipHold();
    var hold = [];
    hold.x = x;
    hold.y = y;
    desktopClipHold = hold;
    hold.timer = setTimeout(function() {
        desktopClipHold = false;
        if (!editor.closed * !!editor.pane) {
            if (desktopInkClip) {
                var discarded = _root.discardDesktopInk();
                desktopInkPointer = false;
            }
            if (desktopSVGContact) {
                var canceled = _root.queueDesktopEditorJob(editor, ["cancel"], false);
                desktopSVGContact = false;
            }
            desktopSVGRelease = [2, 1];
            var opened = _root.openDesktopSVGClipMenu(editor, x, y);
        }
    }, 500);
};
