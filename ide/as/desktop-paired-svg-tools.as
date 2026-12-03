// Copyright (c) 2026 bhgv
// EN: Interpret toolbar, keyboard and camera commands in the SVG thread.
// RU: Разбирать команды палитры, клавиатуры и камеры в потоке SVG.


// EN: Resolve copied tool/action IDs and page coordinates on the document worker.
// RU: Обработать ID инструмента и координаты листа в потоке документа.
desktopSVGTools = function(model, finish, viewport, nodes) {
    var colors = [2382532, 14697540, 2267477, 15774499, 2236962, 10040251];
    return function(code, point) {
        if (!(code - 34)) {
            finish();
            model.select([]);
            model.tool = 9;
        }
        if (Math.max(0, code - 23)) {
            nodes(code);
        } else {
            if (!(code - 23)) {
                viewport(0, 500, 300);
            }
            if ((!(code - 21) + !(code - 22)) * !(model.tool - 8)) {
                viewport(43 - 2 * code, point[0], point[1]);
            }
            if (!(code - 20)) {
                finish();
                var tool = model.tool;
                model.tool = 8;
                if (!(tool - 8)) {
                    model.tool = model.previous;
                }
                model.previous = tool;
            }
            if (!(code - 17) + !(code - 5) + !(code - 6)) {
                finish();
                if (code - 17) {
                    var history = model.history(!(code - 6));
                }
            }
        }
        if (!Math.max(0, code - 23)) {
            var tools = [0, 1, 2, 3, 4];
            var color = Math.max(0, code - 8) * !Math.max(0, code - 14);
            if (color) {
                finish();
                model.color = colors[color - 1];
            }
            if (!(code - 7) + !(code - 8)) {
                model.width = Math.max(1, Math.min(32, model.width + 2 * !(code - 8) - 1));
            }
            if (!(code - 15)) {
                model.fill = !model.fill;
            }
            if (!!tools[code] + !(code - 16) + !(code - 18) + !(code - 19)) {
                finish();
                var next = 5 * !(code - 16) + 6 * !(code - 18) + 7 * !(code - 19);
                if (tools[code]) {
                    next = tools[code];
                }
                if (next - model.tool) {
                    var selection = [];
                    if (model.selected + 1) {
                        selection = [model.selected];
                    }
                    model.select(selection);
                }
                model.tool = next;
            }
        }
    };
};
