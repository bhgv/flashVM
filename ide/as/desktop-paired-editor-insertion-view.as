// Copyright (c) 2026 bhgv
// EN: Send one splice when an edit preserves the visible source range.
// RU: Передать одну правку, когда видимый диапазон исходника сохраняется.


// EN: Encode unchanged viewport geometry and a short replacement.
// RU: Закодировать прежнюю геометрию вида и короткую замену.
packDesktopEditorInsertion = function(command, prior, view) {
    var packed = false;
    if (prior && prior[7] == view[7] && prior[5][0] == view[5][0] &&
        prior[5][7] == view[5][7] && !prior[9] && !view[9]) {
        var baseline = prior[5][0];
        var first = Math.min(prior[5][4], prior[5][5]) - baseline;
        var last = Math.max(prior[5][4], prior[5][5]) - baseline;
        var advance = view[5][4] - baseline;
        var admitted = false;
        if (command[1] == "key" && view[6] == prior[6] + 1) {
            var code = command[2];
            if (code == 0 || code == 8 || code == 46) {
                if (code == 8 && first == last) {
                    first = advance;
                }
                if (code == 46 && first == last) {
                    last = first + prior[2].length - view[2].length;
                }
                admitted = true;
            }
        }
        if (command[1] == "keys" && first == last) {
            var operations = command[2];
            var at = 0;
            while (at < operations.length && operations[at][1] == 0) {
                at = at + 1;
            }
            admitted = at == operations.length && view[6] == prior[6] + at;
        }
        var removed = last - first;
        var inserted = advance - first;
        if (admitted && first >= 0 && last <= prior[2].length && removed >= 0 && removed <= 128 &&
            inserted >= 0 && inserted <= 128 && prior[2].length - removed + inserted == view[2].length) {
            var text = view[2].substr(first, inserted);
            var cut = prior[2].substr(first, removed);
            if (text.indexOf("\n") < 0 && text.indexOf("\r") < 0 && cut.indexOf("\n") < 0 && cut.indexOf("\r") < 0) {
                packed = [view[0], view[6], first, removed, view[5].join(","), text, view[4]].join("\n");
            }
        }
    }
    return packed;
};
