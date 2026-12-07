// Copyright (c) 2026 bhgv
// EN: Keep SVG commands in the same worker order as pointer edits.
// RU: Выполнять команды SVG в очереди жестов её потока.


// EN: Map a copied key and Ctrl state to the SVG command queue.
// RU: Преобразовать клавишу и состояние Ctrl в команду очереди SVG.
desktopSVGKeyCode = function(svg, code, control) {
    var action = 0;
    var handled = false;
    if (control) {
        action = 5 * !(code - 90) + 6 * !(code - 89);
        if (!(code - 73) * !!svg.frame[5].length) {
            var opened = _root.openDesktopSVGId(svg);
            handled = true;
        }
        if (!(code - 67) + !(code - 88)) {
            if (!(code - 88) * !!svg.frame[5].length) {
                var removed = _root.queueDesktopEditorJob(svg, ["copy", true], false);
                var shown = _root.queueDesktopEditorJob(svg, ["view"], false);
            } else {
                var copied = _root.queueDesktopEditorJob(svg, ["copy", false], false);
            }
            handled = true;
        }
        if (!(code - 86)) {
            var pasted = _root.queueDesktopEditorJob(svg, ["paste"], false);
            handled = true;
        }
    } else {
        action = 1 * !(code - 66) + 2 * !(code - 82) + 3 * !(code - 69) +
            4 * !(code - 76) + 16 * !(code - 80) + 18 * !(code - 86) + 19 * !(code - 78);
        action = action + 15 * !(code - 70) + 17 * !(code - 13) + 34 * !(code - 75) +
            25 * (!(code - 8) + !(code - 46));
        action = action + 7 * (!(code - 45) + !(code - 189) + !(code - 109)) +
            8 * (!(code - 43) + !(code - 61) + !(code - 187) + !(code - 107));
        if (Math.max(0, code - 48) * !Math.max(0, code - 54)) {
            action = code - 40;
        }
    }
    if (action) {
        var queued = _root.queueDesktopSVGTool(svg, action, 0, 0);
        handled = true;
    }
    return handled;
};


// EN: Dispatch native keys and committed text to the borrowed SVG pane.
// RU: Направить клавиши и готовый текст в заимствованную SVG-панель.
handleDesktopSVGKey = function(svg, kind, code, phase, text, control) {
    var consumed = true;
    if (svg.styleEdit) {
        if (!(kind - 1) * !!phase * !(code - 27) * !svg.styleEdit.pending) {
            var closed = _root.closeDesktopSVGStyle(svg);
        }
    } else {
        if (svg.frameDraft) {
            if (!(kind - 1) * !!phase * !(code - 120)) {
                var raised = _root.openDesktopSVGFrameEditor(svg);
            }
        } else {
            var entry = svg.objectIdEdit;
            if (entry) {
                if (entry.inline) {
                    consumed = _root.handleDesktopSVGMeasureKey(svg, entry, kind, code, phase, text, control);
                } else {
                    consumed = _root.handleDesktopSVGIdKey(svg, kind, code, phase, text, control);
                }
            } else {
                consumed = _root.handleDesktopSVGCanvasKey(svg, kind, code, phase, text, control);
            }
        }
    }
    return consumed;
};


// EN: Dispatch keys when the pane is focused and its ID field is closed.
// RU: Разобрать клавиши активной панели при закрытом поле ID.
handleDesktopSVGCanvasKey = function(svg, kind, code, phase, text, control) {
    var consumed = true;
    if ((!(code - 13) * control * !!svg.frame + !(code - 27) * svg.sceneTesting) *
        !(kind - 1) * !!phase) {
        var tested = _root.testDesktopSVGMovie(svg);
        var shown = _root.paintDesktopSVGPane(svg);
    } else {
        if (!(kind - 1) * !!phase * !(code - 120)) {
            var opened = _root.openDesktopSVGFrameEditor(svg);
        } else {
            consumed = _root.handleDesktopSVGEditingKey(svg, kind, code, phase, text, control);
        }
    }
    return consumed;
};


// EN: Handle ordinary editing keys after the test session declines them.
// RU: Обработать клавиши редактирования после обработки команд проверки.
handleDesktopSVGEditingKey = function(svg, kind, code, phase, text, control) {
    var consumed = true;
    if (phase + !(kind - 4)) {
        if (svg.scenePlaying) {
            var stopped = _root.stopDesktopSVGPlayback(svg);
            var shown = _root.paintDesktopSVGPane(svg);
        }
    }
    if (!(kind - 4)) {
        var upper = text.toUpperCase();
        var index = 0;
        while (Math.max(0, upper.length - index)) {
            var typed = _root.desktopSVGKeyCode(svg, upper.charCodeAt(index), false);
            index = index + 1;
        }
    } else {
        if (phase) {
            if (!(code - 27)) {
                var cleared = _root.cancelDesktopSVGKeyDrag(svg, desktopScenePaletteContact);
                desktopSVGMoviePress = false;
                if (desktopInkClip) {
                    if (!!desktopInkPane._desktopVector * !!desktopInkPointer) {
                        // EN/RU: Retain the canceled release locally / Принять отменённое отпускание локально.
                        desktopSVGRelease = desktopInkPointer;
                        desktopInkPointer = false;
                    }
                    var discarded = _root.discardDesktopInk();
                    var published = _root.publishDesktopInk();
                }
                if (desktopSVGContact) {
                    desktopSVGRelease = [desktopSVGContact[1], desktopSVGContact[2]];
                }
                desktopSVGContact = false;
                var cancelled = _root.queueDesktopEditorJob(svg, ["cancel"], false);
            } else {
                if (code - 17) {
                    consumed = _root.desktopSVGKeyCode(svg, code, control);
                    consumed = consumed + !control * !!(code - 112) * !!(code - 118) * !!(code - 119);
                }
            }
        }
    }
    return consumed;
};
