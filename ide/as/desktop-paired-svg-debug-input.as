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
        desktopDisDraft = false;
    }
    if (action == 53) {
        var svg = _root.activeDesktopSVG();
        if (svg && svg.frame && !svg.sceneDebug) {
            var started = _root.testDesktopSVGMovie(svg, 0, true);
        }
        handled = true;
    }
    var draft = desktopClipFocus;
    var attached = desktopDebugMenuAttached;
    if (action == 43 || action == 44) {
        if (draft.debugSource && draft.task && _root.desktopDebugSourceCanBreak(draft)) {
            var placed = _root.requestDesktopDebugCaretPoint(draft, action, false);
            handled = true;
        }
        if (!handled && !attached && editor.sceneMovie.debugUnit && editor.sceneMovie.debugLine) {
            var placed = _root.putDesktopMoviePoint(editor, editor.sceneMovie.debugUnit,
                editor.sceneMovie.debugLine, action == 43, false);
            handled = true;
        }
    }
    if (editor && editor.sceneDebug && !attached) {
        if (action == 5) {
            var opened = _root.openDesktopMovieWatch(editor);
            handled = true;
        }
        if (action > 38 && action <= 42) {
            var sent = _root.controlDesktopMovieDebug(editor, action - 38);
            handled = true;
        }
        if (action == 54) {
            var sent = _root.controlDesktopMovieDebug(editor, 5);
            handled = true;
        }
        if (action == 71 && !editor.remoteMovie) {
            if (editor.movieStandalone) {
                var restarted = _root.runDesktopProgramMovie(3, editor.movieSourceLabel, editor.movieLaunchFields);
            } else {
                var restarted = _root.restartDesktopEditedMovie(editor);
            }
            handled = true;
        }
        if (action == 45 || action == 72) {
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


// EN: Resolve one debug toolbar button independently of the overlapping scene layers.
// RU: Найти кнопку тулбара отладки отдельно от перекрывающихся слоёв сцены.
desktopMovieToolbarHit = function(note, x, y) {
    var hit = 0;
    if (note.preview && note.preview.sceneDebug) {
        var pane = note.pane;
        var point = _root.desktopCodeLocal(pane, x, y);
        if (point.y >= 25 && point.y < 46) {
            var count = 7;
            if (note.preview.remoteMovie) {
                count = 6;
            }
            var width = (pane._hitWidth - 12) / count;
            var index = Math.floor((point.x - 6) / width);
            if (index >= 0 && index < count) {
                var button = 10 + index;
                if (index == 6) {
                    button = 7;
                }
                var cell = pane.getInstanceAtDepth(button);
                if (cell && point.x >= cell._x && point.x < cell._x + cell._hitWidth) {
                    hit = button;
                }
            }
        }
    }
    return hit;
};


// EN: Handle one movie command hit without routing it to the guest canvas.
// RU: Обработать нажатие команды ролика, не направляя его в гостевой холст.
handleDesktopMovieNoteCommand = function(note, hit) {
    var editor = note.preview;
    var handled = false;
    if (editor && editor.remoteMovie) {
        if (hit >= 10 && hit <= 15) {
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


// EN: Give a floating Watch edit and the movie toolbar priority over the body of the note.
// RU: Проверить поле Watch и кнопки ролика до обработки содержимого окна.
pressDesktopFloatingNote = function(note, x, y, kind, code) {
    var pane = note.pane;
    var focus = _root.focusDesktopAttachedMovieKeys(note);
    var hit = pane.getChildDepthAtPoint(x, y);
    var toolbar = _root.desktopMovieToolbarHit(note, x, y);
    if (toolbar) {
        hit = toolbar;
    }
    var field = desktopDebugCondition;
    var editing = field.valueWatch && _root.pressDesktopDebugCondition(field.editor, x, y);
    var nativeDrag = false;
    if (!editing) {
        if (hit == 5) {
            var closed = _root.closeDesktopFloatingNote(note);
        } else {
            if (hit == 4) {
                var toggled = _root.toggleDesktopFloatingNote(note);
            } else {
                if (note.crashReport && hit >= 8 && hit <= 10) {
                    if (hit == 8) {
                        var copied = _root.copyDesktopCrashReport(note);
                    } else {
                        var direction = 1;
                        if (hit == 9) {
                            direction = 0 - 1;
                        }
                        var page = _root.moveDesktopCrashReportPage(note, direction);
                    }
                } else {
                    if (!_root.pressDesktopDebugRemote(note, hit) && !_root.handleDesktopMovieNoteCommand(note, hit)) {
                        nativeDrag = _root.routeDesktopFloatingNoteBody(note, x, y, kind, code);
                    }
                }
            }
        }
    }
    if (!nativeDrag && !note.closed && hit != 7) {
        var raised = note.pane.swapDepths(note.pane._parent.getNextHighestDepth());
        var shown = _root.presentDesktopEditor(false, true);
    }
    return nativeDrag;
};
