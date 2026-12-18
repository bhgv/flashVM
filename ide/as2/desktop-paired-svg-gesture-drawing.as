// Copyright (c) 2026 bhgv
// EN: Handle a captured geometry-tool drag after projection to page coordinates.
// RU: Обработать захваченный жест рисования в координатах листа.


// EN: Apply a tool sample to model using borrowed geometry operations.
// RU: Применить точку инструмента к модели с заимствованными операциями геометрии.
desktopSVGDrawingDrag = function(model, tools, point, motion) {
    var figure = tools[0];
    var insert = tools[1];
    var line = tools[2];
    var zoomFrame = tools[3];
    var tool = model.tool;
    var start = model.origin;
    var release = motion[0];
    var moved = motion[1];
    if (!(tool - 8)) {
        if (release) {
            zoomFrame(start, point);
        } else {
            model.draft = figure(2, start, point);
            model.draft[0] = 3198719;
            model.draft[2] = false;
        }
    } else {
        if (release) {
            if (!(tool - 4)) {
                line(start, point);
            } else {
                if (moved) {
                    var added = insert(figure(tool, start, point));
                }
            }
        } else {
            model.draft = figure(tool, start, point);
        }
    }
};
