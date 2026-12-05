// Copyright (c) 2026 bhgv
// EN: Present and edit a pane-local appearance draft before submitting it.
// RU: Показывать и менять черновик оформления панели перед отправкой.


// EN: Convert RGB24 or the no-paint sentinel to the worker's style field.
// RU: Перевести RGB24 или признак отсутствия краски в поле потока документа.
desktopSVGStyleColor = function(value) {
    var result = "none";
    if (value + 1) {
        result = "#" + ("000000" + value.toString(16)).substr(0 - 6);
    }
    return result;
};


// EN: Open an isolated style draft for the acknowledged selection.
// RU: Открыть отдельный черновик для подтверждённого выделения.
openDesktopSVGStyle = function(editor) {
    var selected = editor.frame[5];
    if (!!selected[4] * !editor.styleEdit) {
        var fields = selected[4].split(",");
        var colors = [0, 1, 5];
        var at = 0;
        while (Math.max(0, colors.length - at)) {
            var field = colors[at];
            var value = fields[field];
            fields[field] = 0 - 1;
            if (value.indexOf("none")) {
                fields[field] = ("0x" + value.substr(1)) * 1;
            }
            at = at + 1;
        }
        fields[2] = fields[2] * 1;
        fields[3] = fields[3] * 1;
        fields[4] = fields[4] * 1;
        var draft = [];
        draft.identity = selected[2];
        draft.fields = fields;
        draft.paint = 0;
        draft.pending = false;
        draft.error = "";
        editor.styleEdit = draft;
        desktopSVGStyleOwner = editor;
        var drawn = _root.paintDesktopSVGStyle(editor);
    }
};


// EN: Release the draft and its clip on the display owner.
// RU: Освободить черновик и его клип у владельца отображения.
closeDesktopSVGStyle = function(editor) {
    editor.styleEdit = false;
    desktopSVGStyleOwner = false;
    desktopSVGStyleContact = false;
    var panel = editor.pane.getInstanceAtDepth(18);
    if (panel) {
        var removed = panel.removeMovieClip();
    }
    var shown = _root.presentDesktopEditor(editor.pane);
};


// EN: Submit one checked style transaction and keep the draft on rejection.
// RU: Отправить оформление одной правкой и сохранить черновик при отказе.
applyDesktopSVGStyle = function(editor) {
    var draft = editor.styleEdit;
    var value = draft.fields.slice();
    value[0] = _root.desktopSVGStyleColor(value[0]);
    value[1] = _root.desktopSVGStyleColor(value[1]);
    value[5] = _root.desktopSVGStyleColor(value[5]);
    draft.pending = true;
    var queued = _root.queueDesktopEditorJob(editor, ["objectStyle", draft.identity, value.join(",")], function(result) {
        if (!editor.closed * !!editor.styleEdit) {
            if (!result[1].indexOf("nameRefused")) {
                draft.pending = false;
                draft.error = result[2];
                var drawn = _root.paintDesktopSVGStyle(editor);
            } else {
                var closed = _root.closeDesktopSVGStyle(editor);
                var applied = _root.applyDesktopSVG(editor, result);
            }
        }
    });
};
