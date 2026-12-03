// Copyright (c) 2026 bhgv
// EN: Place the frame source editor on the SVG pane using the ordinary source viewport.
// RU: Размещать редактор кода кадра на панели SVG со штатным видом исходника.


// EN: Build a pane-local caption, code body, diagnostic line and action row.
// RU: Создать заголовок, текст, область диагностики и команды внутри панели.
makeDesktopFrameEditorView = function(editor, width, height) {
    var draft = editor.frameDraft;
    var pane = editor.pane.createEmptyMovieClip("frameActions", 16);
    pane._x = 4;
    pane._y = 24;
    pane._hitWidth = width;
    pane._hitHeight = height;
    var paper = _root.paintDesktopSVGRect(pane, 0, 0, width, height, 15922423);
    var caption = pane.createTextField("caption", 1, 5, 2, width - 10, 18);
    caption.text = "Frame " + draft.number + " ActionScript";
    var body = pane.createTextField("body", 2, 40, 22, Math.max(1, width - 45), Math.max(1, height - 79));
    var style = body.getNewTextFormat();
    style.size = 11;
    style.color = 2107702;
    style.font = "Noto Sans Mono";
    var formatted = body.setNewTextFormat(style);
    body.multiline = true;
    var status = pane.createTextField("status", 4, 5, Math.max(22, height - 55), width - 10, 33);
    var diagnostic = status.getNewTextFormat();
    diagnostic.size = 11;
    diagnostic.color = 9314352;
    var styled = status.setNewTextFormat(diagnostic);
    status.multiline = true;
    status.wordWrap = true;
    var buttons = pane.createEmptyMovieClip("buttons", 5);
    var row = _root.paintDesktopSVGSceneRow(buttons, Math.max(22, height - 20), width, [1, 2, 3],
        ["Apply", "Apply & Test", "Cancel"]);
    return pane;
};


// EN: Rebind an unchanged draft when its SVG pane is redrawn or resized.
// RU: Привязать тот же черновик после перерисовки или изменения размера панели.
paintDesktopFrameEditor = function(editor) {
    var draft = editor.frameDraft;
    if (!!draft * !!editor.pane) {
        var width = Math.max(12, editor.pane._hitWidth - 8);
        var height = Math.max(1, editor.pane._hitHeight - 28);
        var panel = editor.pane.getInstanceAtDepth(16);
        if (!panel + !!(panel._hitWidth - width) + !!(panel._hitHeight - height)) {
            panel = _root.makeDesktopFrameEditorView(editor, width, height);
            draft.pane = panel;
            if (draft.frame) {
                var text = _root.paintDesktopEditor(draft);
            }
            if (draft.task) {
                var resized = _root.resizeDesktopEditor(draft);
            }
        }
        panel.status.text = draft.message;
    }
};


// EN: Publish the current draft and its diagnostic on the paired raster owner.
// RU: Опубликовать черновик и диагностику у владельца парной отрисовки.
showDesktopFrameEditor = function(editor) {
    var painted = _root.paintDesktopFrameEditor(editor);
    var scene = _root.paintDesktopSVGScenePanel(editor);
    var shown = _root.presentDesktopEditor(editor.pane);
};
