// Copyright (c) 2026 bhgv
// EN: Retain immutable paths and bounded Undo in the pane's AS worker.
// RU: Хранить неизменяемые контуры и ограниченную историю в потоке SVG.


// EN: Create a private document with immutable shape revisions and bounded history.
// RU: Создать частный документ с неизменяемыми фигурами и ограниченной историей.
desktopSVGModel = function() {
    var model = [];
    // EN: Each shape stores color, width, fill, nodes, joins, render identity and optional SVG ID.
    // RU: Фигура хранит цвет, толщину, заливку, узлы, стыки, ID отображения и необязательный ID SVG.
    model.shapes = [];
    model.undo = [];
    model.redo = [];
    model.tool = 1;
    model.previous = 1;
    model.fill = 0;
    model.width = 8;
    model.color = 2382532;
    model.camera = [100, 500, 300];
    model.chain = [];
    model.selected = 0 - 1;
    model.node = 0 - 1;
    model.change = 0;
    model.identity = 0;
    model.scene = false;
    model.projected = false;
    model.layer = 0;
    model.frame = 1;
    model.sceneError = "";
    model.loading = "";
    model.frozen = "";
    model.frozenChange = 0 - 1; // EN/RU: Revision used for frozen SVG / ревизия снимка SVG.
    model.ready = false;
    model.identify = function(shapes) {
        var at = 0;
        while (Math.max(0, shapes.length - at)) {
            var shape = shapes[at];
            if (!shape[5]) {
                model.identity = model.identity + 1;
                shape[5] = model.identity;
            }
            at = at + 1;
        }
    };
    // EN: Retain the current authored revision and the cursor that can restore it.
    // RU: Сохранить текущую ревизию и позицию курсора для её восстановления.
    model.remember = function() {
        var entry = model.undo.push([model.shapes, model.scene, model.layer, model.frame]);
        if (Math.max(0, entry - 16)) {
            var removed = model.undo.shift();
        }
        model.redo = [];
        model.change = model.change + 1;
    };
    model.commit = function(shapes) {
        var at = 0;
        var count = 0;
        var valid = !Math.max(0, shapes.length - 32);
        while (valid * Math.max(0, shapes.length - at)) {
            var shape = shapes[at];
            var size = shape[3].length;
            count = count + size;
            valid = size * !Math.max(0, size - 4096) * !Math.max(0, count - 16384);
            at = at + 1;
        }
        var scene = model.scene;
        if (valid * !!scene) {
            scene = model.changeExposure(scene, model.layer, model.frame, shapes);
            valid = model.sceneFits(scene);
        }
        if (valid) {
            var saved = model.remember();
            var tagged = model.identify(shapes);
            model.shapes = shapes;
            model.scene = scene;
            model.projected = false;
        } else {
            if (!model.sceneError) {
                model.sceneError = "Scene capacity reached.";
            }
        }
        return !!valid;
    };
    model.history = function(redo) {
        var pick = model.undo;
        var other = model.redo;
        if (redo) {
            pick = model.redo;
            other = model.undo;
        }
        if (pick.length) {
            var pushed = other.push([model.shapes, model.scene, model.layer, model.frame]);
            var snapshot = pick.pop();
            model.shapes = snapshot[0];
            model.scene = snapshot[1];
            model.layer = snapshot[2];
            model.frame = snapshot[3];
            model.projected = false;
            model.selected = 0 - 1;
            model.node = 0 - 1;
            model.change = model.change + 1;
        }
    };
    return model;
};
