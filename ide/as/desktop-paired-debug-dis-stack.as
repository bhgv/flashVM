// Copyright (c) 2026 bhgv
// EN: Present copied Dis stack frames and select one at the observed stop.
// RU: Показывать копии кадров Dis и выбирать кадр наблюдаемой остановки.


// EN: Decode the bounded frame header before indexing the selected frame's graph.
// RU: Разобрать ограниченный заголовок стека перед индексацией графа выбранного кадра.
recvDesktopDisStack = function(watch, header) {
    var columns = header.split(" ");
    var selected = columns[0] * 1;
    var captions = columns[1].split(",");
    var stack = [];
    var index = 0;
    while (index < captions.length && index < 8 && captions[index]) {
        var caption = _root.desktopWatchText(captions[index], 512);
        var row = [[false, "-", "", caption, ""], "", 0];
        row.frame = String(index);
        var added = stack.push(row);
        index = index + 1;
    }
    watch.stack = stack;
    watch.disFrame = String(selected);
    watch.disRoot = "f" + watch.disFrame;
};


// EN: Draw one selectable stack row with the same hit height as other Watch rows.
// RU: Нарисовать строку стека с той же высотой области выбора, что и у Watch.
paintDesktopDisFrame = function(list, row, watch, index, width) {
    var cell = list.createEmptyMovieClip("frame" + index, index + 1);
    cell._y = index * 18;
    cell._hitWidth = width;
    cell._hitHeight = 18;
    var color = 14673141;
    if (row.frame == watch.disFrame) {
        color = 13737676;
    }
    var fill = _root.paintDesktopSVGRect(cell, 0, 0, width, 17, color);
    var caption = _root.desktopCodeText(cell, "name", 1, 5, 0, width - 10, 17, 2107702);
    caption.text = "#" + row.frame + "  " + row[0][3];
};


// EN: Submit the exact stop key and depth. The acknowledged snapshot marks the selection.
// RU: Передать точный ключ остановки и глубину. Выбор показывает подтверждённый снимок.
selectDesktopDisFrame = function(watch, row) {
    if (watch.disStop && row.frame != watch.disFrame) {
        var sent = desktopChromeCommands.push([1, 61, watch.disStop + " " + row.frame]);
    }
};
