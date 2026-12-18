// Copyright (c) 2026 bhgv
// EN: Route floating MovieClip code window gestures to the normal source worker.
// RU: Направлять жесты окна кода MovieClip штатному потоку исходника.


// EN: Start a title drag, a source selection or one command for this window.
// RU: Начать перенос за заголовок, выделение кода или команду этого окна.
pressDesktopClipWindow = function(draft, x, y) {
    var pane = draft.pane;
    var tab = pane.debugTabs.getChildDepthAtPoint(x, y);
    var button = pane.buttons.getChildDepthAtPoint(x, y);
    var point = _root.desktopCodeLocal(pane, x, y);
    var drag = !tab && !button && point.y <= 24;
    var started = false;
    if (drag) {
        started = _root.startDesktopFloatingDrag(pane, x, y, 52);
    }
    if (tab) {
        var selected = _root.pressDesktopDebugTab(draft, tab);
    } else {
        if (started) {
            desktopActiveDrag.clipCode = draft;
        } else {
            var focused = _root.focusDesktopClipWindow(draft);
            var captured = [draft, drag, point.x, point.y];
            captured.start = [x, y];
            if (button) {
                var handled = _root.pressDesktopClipButton(draft, button);
            } else {
                if (!drag * !!draft.frame * !draft.closeRequest) {
                    captured[4] = _root.placeDesktopFrameCaret(draft, x, y, desktopEditorShift);
                }
            }
            desktopClipPointer = captured;
        }
    }
    return started;
};


// EN: Route a copied button hit to editing or to the pending close decision.
// RU: Направить нажатие в редактор или к текущему решению о закрытии.
pressDesktopClipButton = function(draft, button) {
    if (draft.debugEdit && button != 9) {
        if (button == 1) {
            var applied = _root.applyDesktopDebugEdit(draft);
        }
        if (button == 3 || button == 4) {
            var closed = _root.closeDesktopDebugEdit(draft);
        }
    } else {
        if (!(button - 9)) {
            var toggled = _root.toggleDesktopClipWindow(draft);
        } else {
            if (draft.debugSource) {
                var retired = _root.hideDesktopDebugTabs(draft.debugGroup, true);
                var shown = _root.presentDesktopEditor(false, true);
            } else {
                if (draft.frameBound) {
                    if (Math.max(0, button - 2) * !draft.committing) {
                        var closed = _root.closeDesktopSVGFrameEditor(draft.editor);
                    }
                    if (!(button - 1)) {
                        var applied = _root.applyDesktopSVGFrameEditor(draft.editor, false);
                    }
                } else {
                    var handled = _root.pressDesktopLibrarySourceButton(draft, button);
                }
            }
        }
    }
};


// EN: Apply a library draft or resolve its pending close.
// RU: Применить черновик библиотеки или завершить его запрос закрытия.
pressDesktopLibrarySourceButton = function(draft, button) {
    if (draft.confirmClose) {
        var choice = button;
        if (!(button - 4)) {
            choice = 8;
        }
        var resolved = _root.chooseDesktopClipClose(draft, choice);
    } else {
        if (Math.max(0, button - 2) * !draft.committing) {
            var closed = _root.closeDesktopClipWindow(draft);
        } else {
            if (!(button - 1) * !draft.applying * !draft.detached) {
                draft.applyingClose = true;
                var applied = _root.applyDesktopClipSource(draft, false);
            }
        }
    }
};


// EN: Keep the captured release local and process copied coordinates in the same pane.
// RU: Удержать отпускание и обрабатывать скопированные координаты в той же панели.
routeDesktopClipWindowPointer = function(kind, code, phase, x, y) {
    var mouse = !(kind - 2) * !(code - 1);
    var touch = !(kind - 8) * !(code - 2);
    var primary = mouse + touch;
    var down = mouse * !(phase - 2) + touch * !(phase - 1);
    var held = desktopClipPointer;
    var draft = desktopPointerPane._desktopClipDraft;
    var consumed = false;
    var nativeDrag = false;
    if (!!held * (primary + !(kind - 8) * !(code - 6))) {
        if (!held[0].closed * primary * !down) {
            if (held[1]) {
                var world = _root.desktopCodeLocal(held[0].pane._parent, x, y);
                var moved = _root.moveDesktopClipWindow(held[0], world.x - held[2], world.y - held[3],
                    desktopFrontWidth, desktopFrontHeight);
                var shown = _root.presentDesktopEditor(false, !(phase - 3));
                var distance = Math.abs(x - held.start[0]) + Math.abs(y - held.start[1]);
                if (!(phase - 3) * !Math.max(0, distance - 5)) {
                    if (_root.tapDesktopFloatingTitle(held[0], x, y)) {
                        var toggled = _root.toggleDesktopClipWindow(held[0]);
                    }
                }
            } else {
                if (held[4]) {
                    var selected = _root.placeDesktopFrameCaret(held[0], x, y, true);
                }
            }
        }
        if (!(phase - 3)) {
            desktopClipPointer = false;
        }
        consumed = true;
    } else {
        if (draft) {
            if (down) {
                nativeDrag = _root.pressDesktopClipWindow(draft, x, y);
            }
            if (!(kind - 3) * !hostInput.get("control") * !!draft.frame) {
                var wheel = hostInput.get("wheel");
                var count = Math.max(1, Math.min(24, Math.round(Math.abs(wheel))));
                var scrolled = _root.queueDesktopEditorJob(draft, ["scroll", count * (1 - 2 * !!Math.max(0, wheel))], false);
            }
            consumed = true;
        } else {
            if (desktopClipFocus.closeRequest) {
                consumed = true;
            } else {
                if (down * !!desktopClipFocus) {
                    var blurred = _root.focusDesktopClipWindow(false);
                }
            }
        }
    }
    if (consumed * !nativeDrag) {
        consumed = hostInput.accept();
    }
    return consumed + nativeDrag;
};


// EN: Route code keys to the focused source, including its local Apply action.
// RU: Направить клавиши в активный исходник, включая локальное применение кода.
handleDesktopClipWindowKey = function(draft, kind, code, phase, text, control) {
    if (draft.debugEdit) {
        var handled = true;
        if (kind == 1 && phase && code == 27) {
            var closed = _root.closeDesktopDebugEdit(draft);
        } else {
            if (kind == 1 && phase && control && (code == 13 || code == 83)) {
                var applied = _root.applyDesktopDebugEdit(draft);
            } else {
                handled = _root.handleDesktopEditorKey(draft, kind, code, phase, text, control);
            }
        }
    } else {
        if (draft.debugSource) {
            var handled = _root.handleDesktopMovieSourceKey(draft, kind, code, phase, text, control);
        } else {
            if (draft.frameBound) {
                var handled = _root.handleDesktopFrameEditorKey(draft.editor, kind, code, phase, text, control);
            } else {
                var handled = _root.handleDesktopLibrarySourceKey(draft, kind, code, phase, text, control);
            }
        }
    }
    return handled;
};


// EN: Route editing commands for the focused library source.
// RU: Направить команды в активный исходник библиотеки.
handleDesktopLibrarySourceKey = function(draft, kind, code, phase, text, control) {
    var command = !(kind - 1) * !!phase;
    if (draft.closeRequest) {
        if (command * !(code - 27)) {
            var kept = _root.chooseDesktopClipClose(draft, 8);
        }
        if (command * !(code - 13)) {
            var applied = _root.chooseDesktopClipClose(draft, 6);
        }
    } else {
        if (command * (!(code - 27) + control * !(code - 87)) * !draft.committing) {
            var closed = _root.closeDesktopClipWindow(draft);
        } else {
            if (command * control * (!(code - 13) + !(code - 83))) {
                var saved = _root.pressDesktopLibrarySourceButton(draft, 1);
            } else {
                if (!draft.applying) {
                    var typed = _root.handleDesktopEditorKey(draft, kind, code, phase, text, control);
                }
            }
        }
    }
    return true;
};
