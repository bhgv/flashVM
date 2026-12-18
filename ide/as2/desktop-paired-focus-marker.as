// Copyright (c) 2026 bhgv
// EN: Mark the exact editable pane used by the workspace's file commands.
// RU: Отмечать точное редактируемое окно для файловых команд рабочей области.


// EN: Keep an immediate focus stripe on the active source or drawing pane.
// RU: Немедленно подсветить активную панель исходника или рисунка.
paintDesktopFocusMarker = function() {
    var editor = desktopEditors[desktopEditorActive];
    if (desktopSVGActive) {
        editor = desktopSVG[desktopSVGActive];
    }
    var pane = editor.pane;
    var previous = desktopFocusMarker;
    var width = pane._hitWidth;
    if (!!pane * !pane.getInstanceAtDepth(19) + !pane * !!previous[2] + !!(width - previous[1])) {
        if (previous[2]) {
            var retired = previous[2].removeMovieClip();
        }
        var marker = false;
        if (pane) {
            marker = pane.createEmptyMovieClip("fileTarget", 19);
            var stripe = _root.paintDesktopSVGRect(marker, 1, 1, Math.max(1, width - 2), 3, 2442964);
        }
        desktopFocusMarker = [pane, width, marker];
        desktopScenePalettesDirty = true;
    }
};


// EN: Focus one source editor, repaint local caret state and mirror the slot to Dis.
// RU: Выбрать редактор исходника, обновить курсор и передать его слот в Dis.
focusDesktopSource = function(editor) {
    if (editor.slot - desktopEditorActive) {
        var old = desktopEditors[desktopEditorActive];
        if (old) {
            old.focused = false;
            var cleared = _root.paintDesktopEditor(old);
        }
        desktopEditorActive = editor.slot;
        desktopSVGActive = 0;
        desktopShellActive = 0;
        editor.focused = true;
        var focused = _root.mirrorDesktopLocalFocus(editor.pane, editor.slot);
    }
};
