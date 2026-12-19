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
    if (!draft.width) {
        draft.width = Math.min(480, width - 8);
        draft.height = Math.min(322, height - 8);
    }
    var profile = draft.profile;
    if (!profile) {
        profile = 2;
    }
    var key = draft.key;
    if (!key) {
        key = draft.slot;
    }
    var wide = draft.width;
    var tall = draft.height;
    var extent = false;
    if (draft.maximized) {
        if (!draft.maxRect) {
            draft.maxRect = _root.desktopFloatingMaxRect(width, height);
        }
        extent = draft.maxRect;
        wide = extent[2];
        tall = extent[3];
    }
    var layer = desktopFront.windows.floatingCode;
    if (!draft.worldPosition) {
        var started = _root.startDesktopFloatingWindowPlacement(draft, draft.editor.pane, draft.x, draft.y, false);
        draft.worldPosition = true;
    }
    var pane = draft.pane;
    if (!pane + !!(pane._hitWidth - wide) + !!(pane._hitHeight - tall) +
        !!(draft.frontDepth - desktopFrontDepth)) {
        if (pane) {
            var removed = _root.removeDesktopFloatingPane(pane);
        }
        pane = _root.createDesktopFloatingPane(layer, "clipCode" + draft.editor.slot + "_" + draft.number + "_" + profile);
        pane._desktopClipDraft = draft;
        draft.pane = pane;
        draft.frontDepth = desktopFrontDepth;
        pane._hitWidth = wide;
        pane._hitHeight = tall;
        pane._dragRasterKey = 32768 + draft.editor.slot * 512 + key;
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
    if (!draft.debugSource && !draft.debugEdit) {
        pane._desktopSourceTitle = draft.title + " · AS" + profile;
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
    draft.maxRect = _root.desktopFloatingMaxRect(desktopFrontWidth, desktopFrontHeight);
    var bound = _root.bindDesktopClipWindow(draft, desktopFrontWidth, desktopFrontHeight);
    var focused = _root.focusDesktopClipWindow(draft, true);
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
        var cleared = _root.focusDesktopAttachedMovieKeys(false);
        if (draft.debugSource) {
            desktopDebugMenuAttached = draft.debugGroup.remote;
        }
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
        if (draft.debugEdit) {
            draft.tab.edit = false;
        }
        if (draft.debugSource) {
            draft.editor.movieSource = false;
        } else {
            if (draft.frameBound) {
                draft.editor.frameDraft = false;
            } else {
                if (!draft.debugEdit) {
                    draft.editor.clipDrafts[draft.key] = false;
                }
            }
        }
        if (draft.layoutWorker) {
            var stopped = draft.layoutWorker.close();
        }
        var removed = _root.removeDesktopFloatingPane(draft.pane);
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
