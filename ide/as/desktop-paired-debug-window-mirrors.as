// Copyright (c) 2026 bhgv
// EN: Keep floating source and debugger windows reachable from the shelf and minimap.
// RU: Сделать плавающие окна исходников и отладки доступными с полки и мини-карты.

desktopDebugCardHeight = 24; // EN/RU: Shelf card height / высота карточки полки.
desktopDebugCardStep = 27;   // EN/RU: Shelf card spacing / шаг карточек полки.


// EN: Return the live window owner, shelf caption and overview color for pane.
// RU: Вернуть живого владельца pane, подпись полки и цвет мини-карты.
debugDesktopMirrorEntry = function(pane) {
    var note = pane._desktopNote;
    var source = pane._desktopClipDraft;
    var entry = false;
    if (note && !note.closed) {
        if (note.debugRemote) {
            entry = [note, "Debugger", 4759746];
        }
        if (note.preview.sceneDebug) {
            entry = [note, "Debug Movie", 4759746];
        }
        if (note.debugWatch) {
            entry = [note, "Watch", 3976208];
        }
        if (note.debugOutput) {
            entry = [note, "Output", 10961741];
        }
    }
    if (source && !source.closed && source.pane == pane) {
        entry = [source, source.title || "Code", 4759746];
        if (source.debugSource) {
            entry = [source, "Source", 7366866];
        }
        if (source.debugEdit) {
            entry = [source, "Edit source", 7366866];
        }
    }
    return entry;
};


// EN: Create one compact shelf button and one rectangle with the same live owner on the map.
// RU: Создать кнопку полки и прямоугольник карты с одним владельцем окна.
createDesktopDebugMirrors = function(entry, shelf, atlas, index) {
    var card = shelf.createEmptyMovieClip("card" + index, index + 1);
    card._x = 6;
    card._hitWidth = 68;
    card._hitHeight = desktopDebugCardHeight;
    card._debugMirrorOwner = entry[0];
    var background = _root.paintDesktopSVGRect(card, 0, 0, 68, desktopDebugCardHeight, entry[2]);
    var title = _root.desktopCodeText(card, "label", 1, 3, 3, 62, 18, 16777215);
    var format = title.getNewTextFormat();
    format.size = 10;
    var fitted = title.setNewTextFormat(format);
    title.text = entry[1];
    var mark = atlas.createEmptyMovieClip("mark" + index, index + 1);
    mark._hitWidth = 16;
    mark._hitHeight = 16;
    mark._debugMirrorOwner = entry[0];
    mark._alpha = 72;
    var area = _root.paintDesktopSVGRect(mark, 0, 0, 16, 16, entry[2]);
    return [card, mark];
};


// EN: Update the local mirrors when floating geometry or the desktop front changes.
// RU: Обновить зеркала при изменении плавающих окон или смене снимка стола.
refreshDesktopDebugMirrors = function() {
    var shelf = desktopFront.getInstanceAtDepth(3);
    var right = desktopFront.getInstanceAtDepth(4);
    var layer = desktopFront.windows.floatingCode;
    var cards = shelf.debugWindows;
    var atlas = right.debugWindows;
    var panes = layer.placementPanes;
    var seen = 0;
    var at = 0;
    while (at < panes.length) {
        var pane = panes[at];
        var entry = _root.debugDesktopMirrorEntry(pane);
        if (entry) {
            if (!cards) {
                cards = shelf.createEmptyMovieClip("debugWindows", 219);
                cards.entries = [];
                atlas = right.createEmptyMovieClip("debugWindows", 219);
            }
            var pair = cards.entries[seen];
            if (pair && pair[0]._debugMirrorOwner != entry[0]) {
                var removed = pair[0].removeMovieClip();
                var removed = pair[1].removeMovieClip();
                pair = false;
            }
            if (!pair) {
                pair = _root.createDesktopDebugMirrors(entry, cards, atlas, seen);
                cards.entries[seen] = pair;
            }
            if (pair[0].label.text != entry[1]) {
                pair[0].label.text = entry[1];
            }
            var placed = _root.placeDesktopAtlasCard(pair[1], pane, right.item60);
            seen = seen + 1;
        }
        at = at + 1;
    }
    if (cards) {
        at = cards.entries.length - 1;
        while (at >= seen) {
            var pair = cards.entries.pop();
            var removed = pair[0].removeMovieClip();
            var removed = pair[1].removeMovieClip();
            at = at - 1;
        }
    }
    shelf.debugSpan = seen * desktopDebugCardStep;
    var lane = desktopChromeWorkers[3];
    if (lane.bounds[1]) {
        var limit = Math.max(0, _root.desktopShelfBottom(shelf) - desktopFrontHeight);
        if (limit != lane.bounds[2]) {
            lane.bounds[2] = limit;
            lane.wheelTarget = undefined;
        }
        desktopShelfOffset = Math.min(desktopShelfOffset, limit);
    }
    var shown = _root.showDesktopShelf(desktopShelfOffset);
};


// EN: Resolve a rendered mirror on either rail, and reject closed or replaced owners.
// RU: Найти показанное зеркало на полке или карте, проверив владельца окна.
desktopDebugMirrorAt = function(x, y) {
    var group = false;
    if (x >= 0 && x < 80 && y >= 8) {
        group = desktopFront.getInstanceAtDepth(3).debugWindows;
    }
    if (x >= desktopFrontWidth - 60) {
        group = desktopFront.getInstanceAtDepth(4).debugWindows;
    }
    var owner = false;
    if (group) {
        var child = group.getChildDepthAtPoint(x, y);
        if (child >= 1) {
            var card = group.getInstanceAtDepth(child);
            if (card && card._visible) {
                owner = card._debugMirrorOwner;
            }
        }
    }
    if (!owner || owner.closed || !owner.pane._visible ||
        owner.pane._parent != desktopFront.windows.floatingCode) {
        owner = false;
    }
    return owner;
};


// EN: Reveal the actual pane in the current viewport and keep it in the regular stack.
// RU: Показать окно в текущей видимой области и оставить его в общем порядке отрисовки.
revealDesktopDebugWindow = function(owner) {
    var pane = owner.pane;
    var first = [];
    first.x = 0;
    first.y = 0;
    var mapped = pane.localToGlobal(first);
    var last = [];
    last.x = pane._hitWidth;
    last.y = pane._hitHeight;
    var mapped = pane.localToGlobal(last);
    var pan = desktopLocalPan;
    var scroll = desktopLocalScroll;
    if (first.x < 84 || last.x > desktopFrontWidth - 68) {
        pan = Math.round(pan + 84 - first.x);
    }
    if (first.y < 0 || last.y > desktopFrontHeight - 12) {
        scroll = Math.round(Math.max(0, scroll + first.y));
    }
    if (pan != desktopLocalPan || scroll != desktopLocalScroll) {
        var moved = _root.applyDesktopChromeState(2, [0, pan, scroll, 0, 0, 0, 0, 1]);
    }
    if (pane._desktopClipDraft) {
        var focused = _root.focusDesktopClipWindow(owner, true);
    } else {
        var editor = owner.preview || owner.debugWatch.localEditor || owner.debugOutput;
        if (owner.preview) {
            var focused = _root.focusDesktopAttachedMovieKeys(owner);
        }
        if (editor && editor.sceneDebug && !editor.remoteMovie) {
            desktopMovieDebugger = editor;
            desktopDebugMenuAttached = false;
        }
        var raised = pane.swapDepths(pane._parent.getNextHighestDepth());
        var shown = _root.presentDesktopEditor(false, true);
    }
};
