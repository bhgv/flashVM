// Copyright (c) 2026 bhgv
// EN: Route Watch tab, branch, link, pin and scroll input.
// RU: Обрабатывать вкладки, ветви, ссылки, закрепления и прокрутку Watch.

desktopWatchPress = false; // Captured left button until release / левая кнопка до отпускания.


// EN: Perform one local tab, branch, link or pin action using the painted row.
// RU: Обработать вкладку, ветвь, связь или закрепление по показанной строке.
desktopWatchClick = function(watch, pane, x, y) {
    var canvas = pane.watch;
    var state = canvas.stateBar.getChildDepthAtPoint(x, y);
    var chosen = !!state;
    if (chosen) {
        if (state == 3) {
            var opened = _root.openDesktopAttachedMovie();
        }
        if (state == 4) {
            var picked = _root.chooseDesktopAttachedSymbols(watch);
        }
        if (state == 1 || state == 2) {
            var requested = _root.chooseDesktopDebugState(watch, state == 1);
        }
    } else {
        chosen = canvas.symbolFinder && _root.pressDesktopSymbolSearch(canvas.symbolFinder.search, x, y);
    }
    if (!chosen && watch.mode == 3 && canvas.taskControls) {
        var group = canvas.taskControls.getChildDepthAtPoint(x, y);
        if (group == 1 || group == 2) {
            var sent = _root.controlDesktopDebugTasks(watch, group == 1);
            chosen = true;
        }
    }
    if (!chosen && watch.menu) {
        chosen = _root.chooseDesktopWatchMenu(watch, canvas, x, y);
    }
    if (!chosen) {
        var command = canvas.source.getChildDepthAtPoint(x, y);
        if (command) {
            var navigation = _root.desktopWatchGo(watch, command);
        } else {
            var tab = canvas.tabs.getChildDepthAtPoint(x, y);
            if (tab) {
                watch.mode = tab - 1;
                watch.top = 0;
            }
            if (!tab && !_root.pressDesktopWatchDisplay(watch, pane, x, y) && !_root.clickDesktopWatchGraph(watch, canvas, x, y)) {
                var depth = canvas.rows.getChildDepthAtPoint(x, y);
                var row = watch.rows[watch.top + depth - 1];
                if (depth && row && watch.mode == 3) {
                    var selectedTask = _root.clickDesktopDebugTask(watch, row);
                }
                if (depth && row && watch.mode == 4 && watch.disStop) {
                    var selectedFrame = _root.selectDesktopDisFrame(watch, row);
                }
                if (depth && row && watch.mode != 3 && watch.mode != 4) {
                    var point = _root.desktopCodeLocal(canvas, x, y);
                    var field = row[0];
                    var edge = 18 + Math.min(7, row[2]) * 12;
                    if (row[1] && point.x > canvas._hitWidth - 26 && field[2] && !row.removed) {
                        var changed = _root.toggleDesktopWatchPin(watch, row[1]);
                    } else {
                        if (row[3] && point.x < edge) {
                            watch.open[row[1]] = !watch.open[row[1]];
                        } else {
                            var target = field[1];
                            if (row[7]) {
                                target = row[7];
                            }
                            if (_root.desktopWatchIdentity(target) && (target.indexOf("o") == 0 || watch.mode == 1)) {
                                watch.focus = target;
                                if (watch.mode == 1) {
                                    watch.top = 0;
                                }
                            }
                            watch.selected = row[1];
                            watch.symbol = field[6];
                            watch.sceneSymbol = field[7];
                            watch.sourceNote = "";
                        }
                    }
                }
            }
        }
    }
};


// EN: Handle click and wheel over the graph; let title and borders use normal chrome.
// RU: Обрабатывать клик и колесо над графом, оставляя заголовок и края рамке окна.
routeDesktopWatch = function(kind, code, phase, x, y) {
    var handled = false;
    var primary = kind == 2 && code == 1;
    var secondary = kind == 2 && code == 4 && phase == 2;
    if (primary && desktopWatchPress) {
        if (phase == 3) {
            desktopWatchPress = false;
        }
        handled = hostInput.accept();
    } else {
        var pane = desktopPointerPane;
        var canvas = pane.watch;
        var watch = desktopWatch;
        if (canvas && watch &&
            !desktopFront.getInstanceAtDepth(7).item57) {
            var point = _root.desktopCodeLocal(canvas, x, y);
            var inside = point.x >= 0 && point.x <= canvas._hitWidth &&
                point.y >= 0 && point.y <= canvas._hitHeight;
            if (inside && (secondary || (primary && phase == 2) || (kind == 3 && !hostInput.get("control")))) {
                if (secondary) {
                    var menu = _root.openDesktopWatchRowMenu(watch, canvas, x, y);
                }
                if (primary) {
                    desktopWatchPress = true;
                    var field = desktopDebugCondition;
                    var editing = field.valueWatch == watch && field.editor.pane == pane &&
                        _root.pressDesktopDebugCondition(field.editor, x, y);
                    if (!editing) {
                        var clicked = _root.desktopWatchClick(watch, pane, x, y);
                    }
                }
                if (kind == 3) {
                    watch.menu = false;
                    var wheel = hostInput.get("wheel");
                    var scrolled = _root.scrollDesktopWatchRows(watch, wheel);
                }
                var painted = _root.paintDesktopWatch();
                var shown = _root.presentDesktopEditor(pane, true);
                handled = hostInput.accept();
            }
        }
    }
    return handled;
};
