// Copyright (c) 2026 bhgv
// EN: Route pointer hits in source tools before nearby SVG or desktop actions.
// RU: Направлять события инструментам кода до обработки командами SVG и рабочего стола.


// EN: Determine the source pane under this event, including floating drafts.
// RU: Определить окно исходника под указателем, включая плавающие черновики.
desktopCodePointerEditor = function() {
    var pane = desktopPointerPane;
    var editor = pane._desktopEditor;
    if (pane._desktopClipDraft) {
        editor = pane._desktopClipDraft;
    }
    return editor;
};


// EN: Focus the exact source whose tool was pressed without changing its caret.
// RU: Сфокусировать исходник нажатого инструмента, сохраняя курсор.
focusDesktopCodePane = function(editor) {
    if (editor.pane._desktopClipDraft) {
        if (!editor.focused) {
            var focused = _root.focusDesktopClipWindow(editor);
        }
    } else {
        if (editor.pane._desktopEditor) {
            var focused = _root.focusDesktopSource(editor);
        }
    }
};


// EN: Page the popup with a wheel or track press. Selecting a row applies it.
// RU: Прокрутить подсказки колесом либо нажатием на полосу. Клик по строке применяет её.
routeDesktopCodeChoices = function(editor, kind, code, phase, x, y) {
    var popup = editor.codePopup;
    var clip = editor.pane.codeComplete;
    var handled = false;
    if (!!popup * !!clip) {
        var point = _root.desktopCodeLocal(clip, x, y);
        var inside = !(Math.max(0, 0 - point.x) + Math.max(0, point.x - clip._hitWidth) +
            Math.max(0, 0 - point.y) + Math.max(0, point.y - clip._hitHeight));
        var primary = !(kind - 2) * !(code - 1);
        var capture = desktopCodeScroll;
        var range = Math.max(0, popup.rows.length - popup.page);
        if (primary * !!capture * !!(phase - 2)) {
            var fraction = _root.desktopScrollbarFraction(point.y - 1, capture[1], popup.bar);
            popup.top = Math.round(fraction * range);
            if (!(phase - 3)) {
                desktopCodeScroll = false;
            }
            handled = true;
        } else {
            if (inside * !(kind - 3) * !hostInput.get("control")) {
                var wheel = hostInput.get("wheel");
                var steps = Math.max(1, Math.min(24, Math.round(Math.abs(wheel))));
                popup.top = Math.max(0, Math.min(range, popup.top + steps * (1 - 2 * !!Math.max(0, wheel))));
                handled = true;
            }
            if (inside * primary * !(phase - 2)) {
                if (range * !Math.max(0, clip._hitWidth - 11 - point.x)) {
                    var grab = _root.desktopScrollbarGrab(point.y - 1, popup.bar);
                    var fraction = _root.desktopScrollbarFraction(point.y - 1, grab, popup.bar);
                    popup.top = Math.round(fraction * range);
                    desktopCodeScroll = [editor, grab];
                } else {
                    var row = Math.max(0, Math.floor((point.y - 1) / 19));
                    var applied = _root.acceptDesktopCodeChoice(editor, popup.top + row);
                }
                handled = true;
            }
        }
        if (handled * !!editor.codePopup) {
            var drawn = _root.paintDesktopCodeCompletion(editor);
            var shown = _root.presentDesktopEditor(editor.pane);
        }
    }
    return handled;
};


// EN: Route a help menu or help panel hit without passing it to source selection.
// RU: Направить попадание меню либо панели справки без выделения текста исходника.
routeDesktopCodeHelp = function(editor, kind, code, phase, x, y) {
    var panel = editor.pane.codeHelp;
    var help = editor.codeHelp;
    var handled = false;
    if (!!panel * !!help) {
        var point = _root.desktopCodeLocal(panel, x, y);
        var inside = !(Math.max(0, 0 - point.x) + Math.max(0, point.x - panel._hitWidth) +
            Math.max(0, 0 - point.y) + Math.max(0, point.y - panel._hitHeight));
        if (!(kind - 2) * !(code - 1) * !(phase - 2)) {
            var child = panel.getChildDepthAtPoint(x, y);
            if (inside * help[1] * !(child - 1)) {
                var shown = _root.showDesktopCodeHelp(editor, help[0]);
            } else {
                if (!inside + !help[1] * !(child - 4)) {
                    var closed = _root.closeDesktopCodeHelp(editor, true);
                }
            }
        }
        handled = inside;
    }
    return handled;
};


// EN: Give the topmost editor overlay first choice of this offered native event.
// RU: Дать верхнему наложению редактора первым принять предложенное событие.
routeDesktopCodeToolsPointer = function(kind, code, phase, x, y) {
    var editor = _root.desktopCodePointerEditor();
    if (desktopCodeScroll) {
        editor = desktopCodeScroll[0];
    }
    var handled = _root.pressDesktopAttachedEdit(editor, kind, code, phase, x, y);
    if (!handled) {
        handled = _root.routeDesktopShelfResize(editor, kind, code, phase, x, y);
    }
    if (!handled) {
        handled = _root.routeDesktopDebugSourcePress(editor, kind, code, phase, x, y);
    }
    if (!handled * !!editor * !editor.closed) {
        handled = _root.routeDesktopCodeHelp(editor, kind, code, phase, x, y);
        if (!handled) {
            handled = _root.routeDesktopCodeChoices(editor, kind, code, phase, x, y);
        }
        if (!handled) {
            handled = _root.routeDesktopCodeShelf(editor, kind, code, phase, x, y);
        }
    }
    if (handled) {
        handled = hostInput.accept();
    }
    return handled;
};
