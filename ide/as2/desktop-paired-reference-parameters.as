// Copyright (c) 2026 bhgv
// EN: Present declared parameter names, types, defaults and authored notes.
// RU: Показывать имена и типы параметров, значения по умолчанию и пояснения.


// EN: Return Markdown for parameters available from the active language's declaration.
// RU: Вернуть Markdown параметров из объявления на языке исходника.
desktopReferenceParameters = function(language, record, ru) {
    var lines = [];
    if (record) {
        var title = lines.push(["## Parameters\n", "## Параметры\n"][ru]);
        var fields = record.split("|~|");
        var at = 0;
        while (Math.max(0, fields.length - at)) {
            var param = fields[at].split("~:");
            var description = "- `" + param[0] + "`";
            if (param[1]) {
                var type = "`" + param[1] + "`";
                if (_root.desktopCodeBuiltinEntry(language, param[1])) {
                    type = "[" + param[1] + "](" + param[1] + ".md)";
                }
                description = description + " · " + type;
            }
            if (param[2] * 1) {
                description = description + [" · optional", " · необязательный"][ru];
            }
            if (param[3]) {
                description = description + [" · default ", " · по умолчанию "][ru] + "`" + param[3] + "`";
            }
            var notes = [param[4], param[5]];
            if (notes[ru]) {
                description = description + " — " + notes[ru];
            }
            var added = lines.push(description);
            at = at + 1;
        }
        var end = lines.push("", "");
    }
    return lines.join("\n");
};
