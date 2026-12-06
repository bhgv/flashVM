// Copyright (c) 2026 bhgv
// EN: Show the latest resize outline without a document request per mouse sample.
// RU: Показывать последний контур размера без запроса документу на каждый отсчёт.


// EN: Draw the outline over the displayed window stack, using screen pixels.
// RU: Нарисовать контур в экранных пикселях поверх стека окон.
paintDesktopResizeOutline = function(contact) {
    var rect = contact.rect;
    var parent = contact[0]._parent;
    var first = [];
    first.x = rect[0];
    first.y = rect[1];
    var last = [];
    last.x = rect[0] + rect[2];
    last.y = rect[1] + rect[3];
    var converted = parent.localToGlobal(first);
    var converted = parent.localToGlobal(last);
    var outline = desktopFront.createEmptyMovieClip("resizeOutline", 19);
    var line = outline.lineStyle(2, 2442964, 100);
    var move = outline.moveTo(first.x, first.y);
    var edge = outline.lineTo(last.x, first.y);
    var edge = outline.lineTo(last.x, last.y);
    var edge = outline.lineTo(first.x, last.y);
    var edge = outline.lineTo(first.x, first.y);
    var shown = _root.presentDesktopEditor();
};


// EN: Coalesce successive motion samples until the next preview turn.
// RU: Объединять отсчёты движения до следующего показа контура.
scheduleDesktopResizeOutline = function(contact) {
    if (!contact.timer) {
        contact.timer = setTimeout(function() {
            contact.timer = false;
            if (!!desktopWindowResize * !(desktopFrontDepth - contact.depth)) {
                var painted = _root.paintDesktopResizeOutline(contact);
            }
        }, 12);
    }
};


// EN: Retire the captured mouse and any queued preview.
// RU: Завершить захват и отменить ожидающий показ контура.
cancelDesktopWindowResize = function() {
    var contact = desktopWindowResize;
    desktopWindowResize = false;
    if (contact.timer) {
        var stopped = clearTimeout(contact.timer);
    }
    var outline = desktopFront.getInstanceAtDepth(19);
    if (outline) {
        var removed = outline.removeMovieClip();
        var shown = _root.presentDesktopEditor();
    }
};


// EN: Continue an edge capture after a content refresh with identical geometry.
// RU: Сохранить захват границы при обновлении содержимого с прежней геометрией.
rebindDesktopResizeOutline = function() {
    var contact = desktopWindowResize;
    if (contact) {
        var pane = contact.draft.pane;
        if (contact.note) {
            pane = contact.note.pane;
        }
        if (contact.key) {
            pane = _root.desktopRootWindow(contact.key);
        }
        var original = contact.original;
        if (!!pane * !(pane._x - original[0]) * !(pane._y - original[1]) *
            !(pane._hitWidth * pane._xscale / 100 - original[2]) *
            !(pane._hitHeight * pane._yscale / 100 - original[3])) {
            contact[0] = pane;
            contact.depth = desktopFrontDepth;
            if (contact.moved) {
                var painted = _root.scheduleDesktopResizeOutline(contact);
            }
        } else {
            var canceled = _root.cancelDesktopWindowResize();
        }
    }
};
