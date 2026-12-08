// Copyright (c) 2026 bhgv
// EN: Route common debugger shortcuts and menu commands to the selected local movie.
// RU: Направлять команды меню и клавиши отладчика выбранному локальному ролику.


// EN: Start the active drawing, or address the already selected guest.
// RU: Запустить активный рисунок либо обратиться к выбранному гостю.
routeDesktopMovieDebugMenu = function(action) {
    var editor = desktopMovieDebugger;
    var handled = false;
    if (action == 37 || action == 38) {
        desktopMovieDebugger = false;
    }
    if (action == 53) {
        var svg = _root.activeDesktopSVG();
        if (svg && svg.frame && !svg.sceneDebug) {
            var started = _root.testDesktopSVGMovie(svg, 0, true);
        }
        handled = true;
    }
    if (action == 43 || action == 44) {
        var draft = desktopClipFocus;
        if (draft.debugUnit && draft.frame) {
            var placed = _root.toggleDesktopMovieCaretPoint(draft, action == 43, false);
            handled = true;
        } else {
            if (editor.sceneMovie.debugUnit && editor.sceneMovie.debugLine) {
                var placed = _root.putDesktopMoviePoint(editor, editor.sceneMovie.debugUnit,
                    editor.sceneMovie.debugLine, action == 43, false);
                handled = true;
            }
        }
    }
    if (editor && editor.sceneDebug) {
        if (action == 5) {
            var opened = _root.openDesktopMovieWatch(editor);
            handled = true;
        }
        if (action > 38 && action <= 42) {
            var sent = _root.controlDesktopMovieDebug(editor, action - 38);
            handled = true;
        }
        if (action == 45) {
            var ended = _root.stopDesktopSVGTest(editor);
            handled = true;
        }
    }
    return handled;
};


// EN: Start with F5. At a stop, F5 continues, F10 steps over, F11 steps
// in and Shift+F11 steps out. Modal input keeps its own key dispatch.
// RU: F5 запускает или продолжает, F10 шагает через вызов, F11 входит
// в него, Shift+F11 выходит. Модальное окно сохраняет обработку клавиш.
handleDesktopMovieDebugKey = function(svg, kind, code, phase, control) {
    var handled = false;
    if (kind == 1 && phase && !desktopField && !desktopFileDialog && !desktopClipMenu) {
        var draft = desktopClipFocus;
        if (code == 120 && draft.debugUnit && draft.frame) {
            var point = _root.toggleDesktopMovieCaretPoint(draft, false, true);
            handled = true;
        }
        var editor = desktopMovieDebugger;
        if (!handled && editor && editor.sceneDebug && !control) {
            var command = 0;
            if (code == 116) {
                command = 2;
            }
            if (code == 121) {
                command = 4;
            }
            if (code == 122) {
                command = 3;
                if (desktopEditorShift) {
                    command = 5;
                }
            }
            if (command) {
                if (code == 116 && desktopEditorShift) {
                    var ended = _root.stopDesktopSVGTest(editor);
                } else {
                    var sent = _root.controlDesktopMovieDebug(editor, command);
                }
                handled = true;
            }
        }
        if (!handled && svg.frame && code == 116) {
            var started = _root.testDesktopSVGMovie(svg, 0, !control);
            handled = true;
        }
    }
    return handled;
};


// EN: Handle one movie command hit without routing it to the guest canvas.
// RU: Обработать нажатие команды ролика, не направляя его в гостевой холст.
handleDesktopMovieNoteCommand = function(note, hit) {
    var editor = note.preview;
    var handled = false;
    if (editor && editor.remoteMovie) {
        if (hit >= 10 && hit <= 13) {
            var sent = _root.controlDesktopAttachedMovie(hit);
            handled = true;
        }
    } else {
        if (editor && hit == 7) {
            var log = _root.showDesktopSVGTestOutput(editor);
            handled = true;
        }
        if (editor && editor.sceneDebug && hit > 9 && hit <= 15) {
            if (hit == 15) {
                var watch = _root.openDesktopMovieWatch(editor);
            } else {
                var requested = _root.controlDesktopMovieDebug(editor, hit - 9);
            }
            handled = true;
        }
    }
    return handled;
};


// EN: Give a Watch row or tab its normal pointer behavior inside the floating pane.
// RU: Применить обычные команды строк и вкладок Watch в плавающей панели.
clickDesktopMovieWatch = function(note, x, y) {
    var watch = note.debugWatch;
    if (watch && note.pane.watch) {
        var clicked = _root.desktopWatchClick(watch, note.pane, x, y);
        var drawn = _root.paintDesktopWatchPane(watch, note.pane, note.pane.details, watch.tasks);
    }
};


// EN: Scroll only the visible subset of the local Watch tree or stack.
// RU: Прокрутить видимый список локального дерева Watch или стека.
scrollDesktopMovieWatch = function(note) {
    var watch = note.debugWatch;
    if (watch) {
        var wheel = hostInput.get("wheel");
        var scrolled = _root.scrollDesktopWatchRows(watch, wheel);
        var drawn = _root.paintDesktopWatchPane(watch, note.pane, note.pane.details, watch.tasks);
    }
    return !!watch;
};
