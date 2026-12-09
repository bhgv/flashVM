// Copyright (c) 2026 bhgv
// EN: Decode the owner-confirmed point catalog without touching editor windows.
// RU: Разобрать подтверждённый владельцем каталог точек без доступа к окнам редактора.


// EN: Decode records in text into display indexes and persistent source or module coordinates.
// RU: Преобразовать записи text в индексы представления и позиции исходников либо модулей.
decodeDesktopBreakpoints = function(text) {
    var paths = [];
    var aliases = [];
    var coordinates = [];
    var disPoints = [];
    var rows = text.split("\n");
    var at = 0;
    while (at < rows.length) {
        var row = rows[at].split(" ");
        var path = _root.desktopWatchText(row[2], 512);
        if ((row.length == 3 || row.length == 4) && row[0] == "D" && path) {
            var stored = disPoints.push([row[2], row[1] * 1, _root.desktopWatchText(row[3], 512)]);
        }
        if ((row.length == 3 || row.length == 4) && row[0] == "L" && row[1] * 1 > 0 && path) {
            var file = _root.desktopBreakpointPath(path);
            if (at && rows[at - 1].indexOf("D ") == 0 && disPoints.length) {
                var point = disPoints[disPoints.length - 1];
                point[3] = file;
                point[4] = row[1] * 1;
            }
            if (!paths[file]) {
                paths[file] = [];
            }
            paths[file]["l" + row[1]] = 2;
            if (row.length == 4) {
                paths[file]["l" + row[1]] = 3;
                paths[file]["if" + row[1]] = _root.desktopWatchText(row[3], 512);
            }
        }
        if ((row.length == 3 || row.length == 4) && row[0] * 1 > 0 && path) {
            path = _root.desktopBreakpointPath(path);
            var lines = paths[path];
            if (!lines) {
                lines = [];
                paths[path] = lines;
            }
            lines["l" + row[0]] = 2;
            if (row.length == 4) {
                lines["l" + row[0]] = 3;
                lines["if" + row[0]] = _root.desktopWatchText(row[3], 512);
            }
            var stored = coordinates.push([path, row[0] * 1, lines["if" + row[0]] || ""]);
            if (row[1] * 1 == 1) {
                var parts = path.split("/");
                aliases["/" + parts[parts.length - 1]] = lines;
            }
        }
        at = at + 1;
    }
    return [paths, aliases, coordinates, disPoints];
};
