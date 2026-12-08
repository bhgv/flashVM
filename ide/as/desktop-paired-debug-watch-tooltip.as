// Copyright (c) 2026 bhgv
// EN: Show copied values and link destinations over the local or attached Watch window.
// RU: Показывать копии значений и цели связей над локальным или подключённым Watch.

desktopWatchTip = false; // Pending timer or painted tip / таймер или показанная подсказка.


// EN: Retire a tip when its hit or snapshot changes, repainting only its owning pane.
// RU: Снять подсказку при смене попадания или снимка, перерисовав только её окно.
clearDesktopWatchTip = function() {
    var tip = desktopWatchTip;
    desktopWatchTip = false;
    if (tip.timer) {
        var cancelled = clearTimeout(tip.timer);
    }
    if (tip.clip && tip.pane.watch == tip.canvas) {
        var removed = tip.clip.removeMovieClip();
        var shown = _root.presentDesktopEditor(tip.pane);
    }
};


// EN: Render only the currently pending tip on the exact canvas that admitted the hover.
// RU: Нарисовать только текущую подсказку на холсте, который принял наведение.
paintDesktopWatchTip = function(tip) {
    var note = tip.pane._desktopNote;
    var live = note && !note.closed && note.pane == tip.pane;
    if (!note) {
        live = _root.desktopRootWindow(tip.watch.slot) == tip.pane;
    }
    if (live && desktopWatchTip == tip && tip.pane.watch == tip.canvas &&
        tip.watch.serial == tip.serial && !tip.watch.menu) {
        tip.clip = _root.paintDesktopTooltip(tip.canvas, "valueTip", 9, tip.label, tip.x, tip.y);
        var shown = _root.presentDesktopEditor(tip.pane);
    }
};


// EN: Format a copied field or a visible connector under the pointer, using the field's display format.
// RU: Оформить поле или стрелку под указателем с учётом выбранного формата значения.
desktopWatchHoverText = function(watch, canvas, x, y) {
    var label = "";
    var command = 0;
    if (canvas.displayBar) {
        command = canvas.displayBar.getChildDepthAtPoint(x, y);
    }
    var actions = ["Arrange displays", "Zoom out", "Zoom in", "Fit all displays"];
    if (command) {
        label = actions[command - 1];
    }
    var row = _root.desktopWatchHitRow(watch, canvas, x, y);
    var field = row[0];
    if (!label && field[2] && watch.mode != 3 && watch.mode != 4) {
        var pin = row[9];
        var scope = watch.paths[row[1]][2];
        if (pin) {
            scope = pin[2];
        }
        var name = watch.paths[row[1]][1] || field[3];
        if (pin) {
            name = pin[1];
        }
        label = name + "\n" + _root.desktopWatchValue(field, watch.formats[scope + "/" + row[1]]);
    } else {
        if (!label && watch.mode == 2 && _root.desktopWatchDisplayHit(canvas, x, y)) {
            var edge = _root.desktopWatchDisplayEdgeAt(watch, canvas.displayViewport, x, y);
            if (edge) {
                var name = watch.paths[edge[1][1]][1] || edge[1][0][3];
                label = name + " → " + edge[2][0][1];
            }
        }
    }
    return label;
};


// EN: Wait for a stable pointer over a value or a link in the picked Watch pane.
// RU: Дождаться неподвижного указателя над значением или ссылкой в выбранном Watch.
hoverDesktopWatch = function(pane, x, y) {
    var canvas = pane.watch;
    var watch = pane._desktopNote.debugWatch || desktopWatch;
    var label = "";
    if (canvas && !watch.menu && (watch.ready || (watch.mode == 2 && watch.sampled))) {
        label = _root.desktopWatchHoverText(watch, canvas, x, y);
    }
    var previous = desktopWatchTip;
    if (!label || !previous || previous.canvas != canvas || previous.label != label || previous.serial != watch.serial) {
        var cleared = _root.clearDesktopWatchTip();
        if (label) {
            var tip = [];
            tip.canvas = canvas;
            tip.pane = pane;
            tip.watch = watch;
            tip.serial = watch.serial;
            tip.label = label;
            tip.x = x;
            tip.y = y;
            desktopWatchTip = tip;
            tip.timer = setTimeout(function() {
                tip.timer = false;
                var painted = _root.paintDesktopWatchTip(tip);
            }, 420);
        }
    }
    return !!label;
};
