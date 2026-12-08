// Copyright (c) 2026 bhgv
// EN: Maintain independently movable source windows above the SVG panes.
// RU: Управлять независимо перемещаемыми окнами кода над панелями SVG.


// EN: Clamp one floating code window to the viewport in desktop pixels.
// RU: Удержать одно окно кода в видимой области в пикселях стола.
moveDesktopClipWindow = function(draft, x, y, width, height) {
    var placed = _root.placeDesktopFloatingPane(draft, x, y, width, height);
};


// EN: Compose window chrome around the ordinary editor worker's TextFields.
// RU: Собрать отдельное окно вокруг штатных полей редактора исходников.
bindDesktopClipWindow = function(draft, width, height) {
    var wide = Math.min(480, width - 8);
    var tall = Math.min(322, height - 8);
    if (draft.width) {
        wide = Math.min(draft.width, width - 8);
        tall = Math.min(draft.height, height - 8);
    }
    var extent = false;
    if (draft.maximized) {
        extent = _root.desktopFloatingMaxRect(width, height);
        wide = extent[2];
        tall = extent[3];
    }
    var layer = desktopFront.windows.floatingCode;
    var pane = draft.pane;
    if (!pane + !!(pane._hitWidth - wide) + !!(pane._hitHeight - tall) +
        !!(draft.frontDepth - desktopFrontDepth)) {
        if (pane) {
            var removed = pane.removeMovieClip();
        }
        pane = layer.createEmptyMovieClip("clipCode" + draft.editor.slot + "_" + draft.number,
            Math.max(1, layer.getNextHighestDepth()));
        pane._desktopClipDraft = draft;
        draft.pane = pane;
        draft.frontDepth = desktopFrontDepth;
        pane._hitWidth = wide;
        pane._hitHeight = tall;
        pane._dragRasterKey = 32768 + draft.editor.slot * 512 + draft.slot;
        pane._dragRasterWidth = wide;
        pane._dragRasterHeight = tall;
        pane._dragRasterHeader = 24;
        var skin = _root.drawDesktopChromeItem(pane, 1, 1, [0, 0, wide, tall], 4, "", true);
        var background = _root.paintDesktopSVGRect(pane, 4, 25, wide - 8, tall - 29, 15922423);
        var title = pane.createTextField("caption", 6, 12, 4, wide - 70, 19);
        var format = title.getNewTextFormat();
        format.size = 11;
        format.color = 16185078;
        var styled = title.setNewTextFormat(format);
        var inset = 25 * !!draft.debugGroup;
        var body = pane.createTextField("body", 2, 40, 26 + inset, wide - 44, tall - 75 - inset);
        var style = body.getNewTextFormat();
        style.size = 11;
        style.color = 2107702;
        var styled = body.setNewTextFormat(style);
        body.multiline = true;
        var status = pane.createTextField("status", 4, 6, tall - 47, wide - 12, 25);
        status.multiline = true;
        status.wordWrap = true;
        draft.buttonsDrawn = false;
        var controls = _root.paintDesktopClipButtons(draft);
        var tabs = _root.paintDesktopDebugTabs(draft);
        if (draft.task) {
            var resized = _root.resizeDesktopEditor(draft);
        }
        if (draft.frame) {
            var painted = _root.paintDesktopEditor(draft);
        }
    }
    pane._desktopSourceTitle = draft.title;
    if (!draft.debugSource) {
        pane._desktopSourceTitle = draft.title + " · AS2";
    }
    pane.caption.text = pane._desktopSourceTitle;
    pane.status.text = draft.message;
    if (extent) {
        pane._x = extent[0];
        pane._y = extent[1];
    } else {
        var moved = _root.moveDesktopClipWindow(draft, draft.x, draft.y, width, height);
    }
};


// EN: Toggle the draft's viewport extent independently of its drawing.
// RU: Переключить разворот исходника независимо от окна рисунка.
toggleDesktopClipWindow = function(draft) {
    draft.maximized = !draft.maximized;
    var bound = _root.bindDesktopClipWindow(draft, desktopFrontWidth, desktopFrontHeight);
    var focused = _root.focusDesktopClipWindow(draft, true);
};


// EN: Paint actions for either normal editing or an explicit close decision.
// RU: Нарисовать команды редактирования либо явного решения о закрытии.
paintDesktopClipButtons = function(draft) {
    var pane = draft.pane;
    if (!!pane * (!draft.buttonsDrawn + !!(draft.buttonsConfirm - !!draft.confirmClose))) {
        var wide = pane._hitWidth;
        var tall = pane._hitHeight;
        var buttons = pane.createEmptyMovieClip("buttons", 5);
        if (draft.debugSource) {
            var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide, [3], ["Close"]);
        } else {
            if (draft.confirmClose) {
                if (draft.detached) {
                    var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide,
                        [7], ["Cancel"]);
                } else {
                    var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide,
                        [6, 7], ["Accept", "Cancel"]);
                }
            } else {
                var row = _root.paintDesktopSVGSceneRow(buttons, tall - 21, wide, [1, 3], ["Accept", "Cancel"]);
            }
        }
        var maximize = _root.paintDesktopSVGSceneButton(buttons, 9, "□", [wide - 54, 3, 24, 19], false);
        var close = _root.paintDesktopSVGSceneButton(buttons, 4, "×", [wide - 27, 3, 24, 19], false);
        draft.buttonsDrawn = true;
        draft.buttonsConfirm = !!draft.confirmClose;
    }
};


// EN: Focus the source worker and admit pointer input against the displayed stacking order.
// RU: Сфокусировать поток исходника и принимать указатель по показанному порядку окон.
focusDesktopClipWindow = function(draft, geometryChanged) {
    var old = desktopClipFocus;
    if (old) {
        old.focused = false;
        var painted = _root.paintDesktopEditor(old);
    }
    desktopClipFocus = draft;
    if (draft) {
        desktopTutorialFocused = false;
        draft.focused = true;
        var pane = draft.pane;
        var depth = pane._parent.getNextHighestDepth();
        if (Math.max(0, depth - pane.getDepth() - 1)) {
            var raised = pane.swapDepths(depth);
            geometryChanged = true;
        }
        var painted = _root.paintDesktopEditor(draft);
    }
    var shown = _root.presentDesktopEditor(false, geometryChanged);
};


// EN: Rebind live drafts after a scene commit or native viewport resize.
// RU: Перепривязать живые черновики после смены сцены или размера окна.
bindDesktopClipWindows = function(editor, width, height) {
    if (editor.movieSource) {
        var bound = _root.bindDesktopClipWindow(editor.movieSource, width, height);
    }
    if (editor.frameDraft) {
        var bound = _root.bindDesktopClipWindow(editor.frameDraft, width, height);
    }
    var at = 1;
    while (Math.max(0, editor.clipDrafts.length - at)) {
        var draft = editor.clipDrafts[at];
        if (draft) {
            var bound = _root.bindDesktopClipWindow(draft, width, height);
        }
        at = at + 1;
    }
};


// EN: Close this draft and release any reserved SVG command.
// RU: Закрыть черновик и освободить зарезервированную команду SVG.
closeDesktopClipWindow = function(draft) {
    if (!!draft * !draft.closed) {
        if (draft.check) {
            var canceled = draft.check.cancel();
        }
        if (draft.navigationTask) {
            var canceled = draft.navigationTask.cancel();
        }
        if (!!desktopClipFocus * !(desktopClipFocus.windowId - draft.windowId)) {
            desktopClipFocus = false;
        }
        if (draft.debugSource) {
            draft.editor.movieSource = false;
        } else {
            if (draft.frameBound) {
                draft.editor.frameDraft = false;
            } else {
                draft.editor.clipDrafts[draft.slot] = false;
            }
        }
        var removed = draft.pane.removeMovieClip();
        var retired = _root.retireDesktopEditor(draft);
        var released = _root.releaseDesktopFrameEdit(draft.editor, draft);
        if (!draft.editor.closed) {
            var shown = _root.presentDesktopEditor(false, true);
        }
    }
};


// EN: Close all drafts belonging to a document being retired.
// RU: Закрыть все черновики закрываемого документа.
retireDesktopClipWindows = function(editor) {
    var at = 1;
    while (Math.max(0, editor.clipDrafts.length - at)) {
        var removed = _root.closeDesktopClipWindow(editor.clipDrafts[at]);
        at = at + 1;
    }
};
