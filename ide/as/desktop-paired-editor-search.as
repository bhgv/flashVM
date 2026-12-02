// Copyright (c) 2026 bhgv
// EN: Find or replace a confirmed query against the AS worker's live source.
// RU: Выполнить подтверждённый поиск или замену по живому исходнику потока AS.


searchDesktopEditor = function(model, needle, replacement, replace) {
    var status = "No match";
    if (needle.length) {
        var first = model.text.indexOf(needle, model.caret * !replace);
        if (!(first + 1) * !replace) {
            first = model.text.indexOf(needle);
        }
        if (first + 1) {
            status = "";
            if (replace) {
                var parts = model.text.split(needle);
                var size = model.text.length + (parts.length - 1) * (replacement.length - needle.length);
                if (Math.max(0, size - 2097152)) {
                    status = "Replacement exceeds the source size limit";
                } else {
                    var revision = model.change;
                    var source = parts.join(replacement);
                    var changed = model.replace(0, model.text.length, source, false);
                    if (!(model.change - revision) * (Math.abs(needle.length - replacement.length) + !!needle.indexOf(replacement))) {
                        status = "Replacement exceeds the source size limit";
                    }
                }
            } else {
                model.anchor = first;
                var selected = model.move(first + needle.length, true);
            }
        }
    }
    return status;
};


// EN/RU: Decode the two confirmed single-line fields / Прочитать два подтверждённых поля.
queueDesktopEditorSearch = function(wire) {
    var editor = desktopEditors[("0x" + wire.substr(37, 8)) * 1];
    var query = wire.substr(53);
    var split = query.indexOf("\n");
    if (!!editor * (split + 1)) {
        var queued = _root.queueDesktopEditorJob(editor, ["search", query.substr(0, split),
            query.substr(split + 1), !wire.substr(45, 8).indexOf("00000001")], false);
    }
};
