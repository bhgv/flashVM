// Copyright (c) 2026 bhgv
// EN: Encode a short insertion that keeps the previous visible source range.
// RU: Кодировать короткую вставку с сохранением прежнего видимого фрагмента.


// EN: Return a compact reply for a batch inserted into the previous view, or false.
// RU: Вернуть короткий ответ для вставки в прежний вид либо false.
packDesktopEditorInsertion = function(command, prior, view) {
    var packed = false;
    if (command[1] == "keys" && prior && prior[7] == view[7] && prior[5][0] == view[5][0] &&
        prior[5][7] == view[5][7] && !prior[9] && !view[9] && prior[5][4] == prior[5][5]) {
        var operations = command[2];
        var caret = prior[5][4];
        var offset = caret - prior[5][0];
        var target = view[5][4] - caret;
        if (offset >= 0 && offset <= prior[2].length && target > 0 && target <= 128 &&
            view[6] == prior[6] + operations.length && view[2].length == prior[2].length + target) {
            var at = 0;
            while (at < operations.length && operations[at][1] == 0 &&
                operations[at][4].indexOf("\n") < 0 && operations[at][4].indexOf("\r") < 0) {
                at = at + 1;
            }
            if (at == operations.length) {
                var text = view[2].substr(offset, target);
                if (text.indexOf("\n") < 0 && text.indexOf("\r") < 0) {
                    packed = [view[0], view[6], offset, view[5].join(","), text].join("\n");
                }
            }
        }
    }
    return packed;
};
