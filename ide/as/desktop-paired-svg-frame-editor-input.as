// Copyright (c) 2026 bhgv
// EN: Route focused frame edit input to the ordinary source worker.
// RU: Направлять ввод редактора кадра штатному потоку исходника.


// EN: Reserve workspace shortcuts while editing a draft. Ctrl+Enter applies
// and tests; Escape can cancel until the accepted commit is in flight.
// RU: Удерживать команды рабочего пространства при вводе черновика.
// Ctrl+Enter применяет и проверяет; Esc доступна до отправки принятой правки.
handleDesktopFrameEditorKey = function(editor, kind, code, phase, text, control) {
    var draft = editor.frameDraft;
    var command = !(kind - 1) * !!phase;
    if (command * !(code - 27) * !draft.committing) {
        var closed = _root.closeDesktopSVGFrameEditor(editor);
    } else {
        if (command * control * (!(code - 13) + !(code - 83))) {
            var applied = _root.applyDesktopSVGFrameEditor(editor, !(code - 13));
        } else {
            if (!draft.applying) {
                var typed = _root.handleDesktopEditorKey(draft, kind, code, phase, text, control);
            }
        }
    }
    return true;
};


// EN: Copy one caret hit in scalar units to the draft's private editor worker.
// RU: Передать позицию курсора в скалярах потоку редактора черновика.
placeDesktopFrameCaret = function(draft, x, y, extend) {
    var point = draft.pane.getTextScalarAtPoint(2, x, y);
    if (!!draft.frame * !draft.applying * (point + 1)) {
        var placed = _root.queueDesktopEditorJob(draft, ["point", draft.frame[5][0], point, extend], false);
    }
    return point + 1;
};
