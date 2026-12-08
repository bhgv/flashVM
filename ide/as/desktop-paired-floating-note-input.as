// Copyright (c) 2026 bhgv
// EN: Move, resize and maximize independently hosted text windows.
// RU: Перемещать, менять размер и разворачивать независимые текстовые окна.


// EN: Toggle extent while preserving the previous normal geometry.
// RU: Переключить разворот с сохранением прежней обычной геометрии.
toggleDesktopFloatingNote = function(note) {
    note.maximized = !note.maximized;
    note.maxRect = _root.desktopFloatingMaxRect(desktopFrontWidth, desktopFrontHeight);
    var bound = _root.bindDesktopFloatingNote(note, desktopFrontWidth, desktopFrontHeight);
    var shown = _root.presentDesktopEditor(false, true);
};


// EN: Commit the copied final native position or a double title tap.
// RU: Применить скопированную конечную позицию либо двойной щелчок по заголовку.
finishDesktopFloatingNoteDrop = function(drop, endX, endY) {
    var note = drop.note;
    var pane = drop.pane;
    if (!note.closed) {
        var tap = hostInput.get("dragTravel") <= 5;
        if (tap && _root.tapDesktopFloatingTitle(note, endX, endY)) {
            var toggled = _root.toggleDesktopFloatingNote(note);
        } else {
            if (!tap) {
                note.titleTap = false;
            }
            var x = pane._x;
            var y = pane._y;
            var moved = _root.placeDesktopFloatingPane(note, x + (endX - drop.startX) / desktopFrontTableScale,
                y + (endY - drop.startY) / desktopFrontTableScale,
                desktopFrontWidth, desktopFrontHeight);
            var raised = pane.swapDepths(pane._parent.getNextHighestDepth());
            desktopPresentation = desktopPresentation + 1;
            var shown = hostInput.publishFrame(desktopPresentation, false, (pane._x - x) * desktopFrontTableScale, (pane._y - y) * desktopFrontTableScale);
        }
    }
};


// EN: Close one floating text window and free its raster identity.
// RU: Закрыть одно плавающее текстовое окно и освободить его номер растера.
closeDesktopFloatingNote = function(note) {
    if (!!desktopReferenceSearch * !(desktopReferenceSearch.id - note.id)) {
        var closed = _root.closeDesktopReferenceSearch(note);
    }
    if (desktopAttachedMovieKeyNote == note) {
        var blurred = _root.focusDesktopAttachedMovieKeys(false);
    }
    note.closed = true;
    desktopNotes[note.id] = false;
    var removed = note.pane.removeMovieClip();
    if (note.preview) {
        var editor = note.preview;
        note.preview = false;
        if (editor.remoteMovie) {
            var closed = _root.closeDesktopAttachedMovie(editor);
        } else {
            var stopped = _root.stopDesktopSVGTest(editor);
        }
    }
    var shown = _root.presentDesktopEditor(false, true);
};


// EN: Route a title, corner-control or wheel gesture to the top independent note.
// RU: Направить заголовок, угловую кнопку или колесо верхнему независимому окну.
routeDesktopFloatingNote = function(kind, code, phase, x, y) {
    var held = desktopNotePointer;
    var note = desktopPointerPane._desktopNote;
    var pointer = (kind == 2 && code == 1) || (kind == 8 && code == 2);
    var down = (kind == 2 && phase == 2) || (kind == 8 && phase == 1);
    var handled = false;
    var nativeDrag = false;
    if (!!desktopReferenceSearch * pointer * down * (!note + !!(desktopReferenceSearch.id - note.id))) {
        var closed = _root.closeDesktopReferenceSearch(desktopReferenceSearch);
    }
    if (!!held * (pointer + !(kind - 8) * !(code - 6))) {
        var note = held[0];
        if (pointer && !note.closed) {
            var world = _root.desktopCodeLocal(note.pane._parent, x, y);
            var moved = _root.placeDesktopFloatingPane(note, world.x - held[1], world.y - held[2],
                desktopFrontWidth, desktopFrontHeight);
            var shown = _root.presentDesktopEditor(false, true);
        }
        if (!(phase - 3) + !(kind - 8) * !(code - 6)) {
            desktopNotePointer = false;
        }
        handled = true;
    } else {
        if (note) {
            var pane = note.pane;
            if (note.debugWatch && kind == 2 && code == 4 && phase == 2) {
                var watch = note.debugWatch;
                var menu = _root.openDesktopWatchRowMenu(watch, pane.watch, x, y);
                var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
                var shown = _root.presentDesktopEditor(pane);
            }
            if (pointer && down) {
                var focus = _root.focusDesktopAttachedMovieKeys(note);
                var hit = pane.getChildDepthAtPoint(x, y);
                if (!!hit * !(hit - 5)) {
                    var closed = _root.closeDesktopFloatingNote(note);
                } else {
                    if (!!hit * !(hit - 4)) {
                        var toggled = _root.toggleDesktopFloatingNote(note);
                    } else {
                        if (!_root.handleDesktopMovieNoteCommand(note, hit)) {
                            nativeDrag = _root.routeDesktopFloatingNoteBody(note, x, y, kind, code);
                        }
                    }
                }
                if (!nativeDrag * !note.closed * (!hit + !!(hit - 7))) {
                    var raised = note.pane.swapDepths(note.pane._parent.getNextHighestDepth());
                    var shown = _root.presentDesktopEditor(false, true);
                }
            }
            if (kind == 3 && note.preview && note.preview.sceneDebug) {
                var point = _root.desktopCodeLocal(pane, x, y);
                var scrolled = _root.routeDesktopMovieClipTree(note, point.x, point.y, hostInput.get("wheel"));
            }
            if (kind == 3 && !note.preview) {
                if (!_root.scrollDesktopMovieWatch(note) * !!desktopReferenceSearch *
                    !(desktopReferenceSearch.id - note.id)) {
                    var wheel = hostInput.get("wheel");
                    var moved = _root.moveDesktopReferenceSuggestion(note, 1 - 2 * !!Math.max(0, wheel));
                } else {
                    var details = pane.details;
                    details.scroll = Math.max(1, Math.min(details.maxscroll, details.scroll - hostInput.get("wheel")));
                }
                var shown = _root.presentDesktopEditor(pane);
            }
            handled = true;
        }
    }
    if (handled * !nativeDrag) {
        handled = hostInput.accept();
    }
    return handled + nativeDrag;
};


// EN: Start a title drag or send a primary press to the frozen guest stage.
// RU: Начать перенос за заголовок либо передать нажатие сцене гостя.
routeDesktopFloatingNoteBody = function(note, x, y, kind, code) {
    var pane = note.pane;
    var nativeDrag = false;
    var point = _root.desktopCodeLocal(pane, x, y);
    if (point.y <= 24) {
        nativeDrag = _root.startDesktopFloatingDrag(pane, x, y, 54);
        if (nativeDrag) {
            desktopActiveDrag.note = note;
        } else {
            desktopNotePointer = [note, point.x, point.y];
        }
    } else {
        var watch = _root.clickDesktopMovieWatch(note, x, y);
        if (note.reference) {
            var opened = _root.pressDesktopReference(note, x, y);
        }
        if (note.preview && note.preview.sceneMovie) {
            var picked = _root.routeDesktopMovieClipTree(note, point.x, point.y, 0);
            if (!picked) {
                var stage = _root.mapDesktopSVGTestPointer(note.preview, x, y);
                if (stage[0]) {
                    if (note.preview.sceneDebug && note.preview.sceneMovie.debugStop) {
                        var inspected = _root.pressDesktopPausedMovieClip(note.preview, stage);
                    } else {
                        if (!note.preview.remoteMovie) {
                            var captured = _root.pressDesktopSVGMovie(note.preview, stage, kind, code);
                        }
                    }
                }
            }
        }
    }
    return nativeDrag;
};
