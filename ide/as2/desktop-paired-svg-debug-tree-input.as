// Copyright (c) 2026 bhgv
// EN: Route MovieClip tree gestures to the detached debugger scene.
// RU: Направлять жесты дерева MovieClip в снимок сцены отладчика.


// EN: Select, fold or open the row whose stored position matches this click.
// RU: Выделить, свернуть или открыть строку в координатах щелчка.
pressDesktopMovieClipRow = function(note, tree, entry, x) {
    var editor = note.preview;
    var row = entry[0];
    var key = "clip:" + row[0];
    if (x < 12 + Math.min(7, entry[1]) * 9 && tree.children[key] && row[0] != tree.focus) {
        tree.closed[key] = !tree.closed[key];
        var drawn = _root.paintDesktopMovieClipTree(editor, note.pane);
        var shown = _root.presentDesktopEditor(note.pane);
    } else {
        var id = row[0] * 1;
        var now = getTimer();
        if (tree.tap && tree.tap[0] == id && now - tree.tap[1] <= 380) {
            tree.tap = false;
            if (row[1] == 0) {
                id = 0;
            }
            var focused = _root.requestDesktopMovieClip(editor, 1, id, 0, 0 - 1);
        } else {
            tree.tap = [id, now];
            var selected = _root.requestDesktopMovieClip(editor, 0, id, 0, 0 - 1);
        }
    }
};


// EN: Follow one of the scope navigation buttons at a local horizontal point.
// RU: Выполнить переход по кнопке в локальной горизонтальной координате.
pressDesktopMovieClipNavigation = function(editor, tree, x) {
    if (x < 42) {
        var direction = 1;
        if (x < 21) {
            direction = 0 - 1;
        }
        var index = _root.desktopMovieClipVisit(tree, direction);
        if (index >= 0) {
            var visited = _root.requestDesktopMovieClip(editor, 1, tree.history[index], 0, index);
        }
    } else {
        if (x < 89) {
            var stage = _root.requestDesktopMovieClip(editor, 1, 0, 0, 0 - 1);
        } else {
            tree.timeline = !tree.timeline;
            if (tree.timeline) {
                var requested = _root.requestDesktopMovieClip(editor, 1, tree.focus, 0, 0 - 1);
            }
            var drawn = _root.paintDesktopMovieClipTree(editor, editor.movieWindow.pane);
            var shown = _root.presentDesktopEditor(editor.movieWindow.pane);
        }
    }
};


// EN: Dispatch a click or scroll inside the clip shelf, consuming its empty space as well.
// RU: Обработать щелчок или прокрутку полки, включая её пустые области.
routeDesktopMovieClipTree = function(note, x, y, wheel) {
    var editor = note.preview;
    var shelf = note.pane.getInstanceAtDepth(32);
    var inside = false;
    if (editor.sceneDebug && shelf && editor.sceneMovie) {
        x = x - shelf._x;
        y = y - shelf._y;
        inside = x >= 0 && x < shelf.hitWidth && y >= 0 && y < shelf.hitHeight;
        if (inside) {
            var tree = editor.movieClipTree;
            if (wheel) {
                if (tree.timeline) {
                    tree.frameFirst = Math.max(0, Math.min(tree.frameMax, tree.frameFirst - wheel));
                } else {
                    tree.scroll = Math.max(0, Math.min(tree.scrollMax, tree.scroll - wheel));
                }
                var drawn = _root.paintDesktopMovieClipTree(editor, note.pane);
                var shown = _root.presentDesktopEditor(note.pane);
            } else {
                if (y < 20) {
                    var visited = _root.pressDesktopMovieClipNavigation(editor, tree, x);
                } else {
                    if (tree.timeline) {
                        if (y >= 21 && y < 41 && x >= shelf.hitWidth - 54) {
                            tree.showDepths = !tree.showDepths;
                            tree.frameFirst = 0;
                            var drawn = _root.paintDesktopMovieClipTree(editor, note.pane);
                            var shown = _root.presentDesktopEditor(note.pane);
                        }
                        if (y >= 41 && !tree.showDepths) {
                            var row = tree.frameVisible[Math.floor((y - 41) / 21)];
                            if (row) {
                                var opened = _root.openDesktopMovieClipLocation(editor, row[2], row[3], row[5]);
                            }
                        }
                    } else {
                        if (y < shelf.rowsTop) {
                            tree.showGraphics = !tree.showGraphics;
                            editor.movieShowGraphics = tree.showGraphics;
                            tree.tap = false;
                            var drawn = _root.paintDesktopMovieClipTree(editor, note.pane);
                            var shown = _root.presentDesktopEditor(note.pane);
                        } else {
                            var entry = tree.visible[Math.floor((y - shelf.rowsTop) / 32)];
                            if (entry) {
                                var chosen = _root.pressDesktopMovieClipRow(note, tree, entry, x);
                            }
                        }
                    }
                }
            }
        }
    }
    return inside;
};
