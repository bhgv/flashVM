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
    model.viewWide = 1000; // EN/RU: Visible width at 100% / видимая ширина при 100%.
    model.viewHigh = 600;  // EN/RU: Visible height at 100% / видимая высота при 100%.
    model.chain = [];
    model.selected = 0 - 1;
    model.node = 0 - 1;
    model.selection = []; // EN/RU: Selected figures in gesture order / фигуры по порядку выбора.
    model.anchors = []; // EN/RU: Selected anchors of the active path / узлы активного пути.
    model.marquee = false; // EN/RU: Original selection during a box drag / выделение до рамки.
    model.pivotMode = false; // EN/RU: Highlight the active center / выделять редактируемый центр.
    model.pivotDraft = false; // EN/RU: Uncommitted center during drag / черновик центра при переносе.
    model.change = 0;
    model.identity = 0;
    model.scene = false;
    model.symbolSlot = 0; // EN/RU: Open library slot or zero / открытый символ или ноль.
    model.symbolParents = []; // EN/RU: Prior [slot, layer, frame] cursors / прежние позиции.
    model.clipSerial = 0; // EN/RU: Max assigned clip number / выданный номер клипа.
    model.projected = false;
    model.layer = 0;
    model.frame = 1;
    model.sceneError = "";
    model.loading = "";
    model.frozen = "";
    model.frozenChange = 0 - 1; // EN/RU: Revision used for frozen SVG / ревизия снимка SVG.
    model.ready = false;

    // EN/RU: Check the active layer's edit lock / Проверить блокировку редактирования слоя.
    model.locked = function() {
        return !!model.scene * !!model.sceneValue()[0][model.layer][3];
    };

    // EN/RU: Locate an integer selection member / Найти индекс в списке выделения.
    model.selectionIndex = function(indices, index) {
        var at = 0;
        var found = 0 - 1;
        while (!(found + 1) * Math.max(0, indices.length - at)) {
            if (!(indices[at] - index)) {
                found = at;
            }
            at = at + 1;
        }
        return found;
    };

    // EN: Resolve stable selected indices, accepting legacy single-object commands.
    // RU: Вернуть индексы выделения с учётом команд для одной фигуры.
    model.picked = function() {
        var result = [];
        if (!!model.shapes[model.selected] * !!(model.selected + 1)) {
            result = [model.selected];
            var group = model.selection;
            if (group.length * !(group[group.length - 1] - model.selected)) {
                result = group;
            }
        }
        return result;
    };

    // EN: Adopt copied selection indices and reset the previous node selection.
    // RU: Принять индексы выделенных фигур и сбросить прежнее выделение узлов.
    model.select = function(indices) {
        model.pivotMode = false;
        model.pivotDraft = false;
        model.selection = indices;
        model.selected = 0 - 1;
        if (indices.length) {
            model.selected = indices[indices.length - 1];
        }
        model.anchors = [];
        model.node = 0 - 1;
        model.controlPoint = 1;
    };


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
        var entry = model.undo.push([model.shapes, model.scene, model.layer, model.frame, model.symbolSlot,
            model.symbolParents]);
        if (Math.max(0, entry - 16)) {
            var removed = model.undo.shift();
        }
        model.redo = [];
        model.change = model.change + 1;
    };
    model.commit = function(shapes) {
        var at = 0;
        var count = 0;
        var locked = model.locked();
        var scene = model.scene;
        var valid = !Math.max(0, shapes.length - 32) * !locked;
        if (locked) {
            model.sceneError = "Layer is locked.";
        }
        while (valid * Math.max(0, shapes.length - at)) {
            var shape = shapes[at];
            if (!scene * !!shape[11]) {
                scene = model.rootScene();
            }
            var size = shape[3].length;
            count = count + size;
            valid = size * !Math.max(0, size - 4096) * !Math.max(0, count - 16384);
            at = at + 1;
        }
        if (valid * !!scene) {
            var scope = model.changeExposure(model.sceneValue(), model.layer, model.frame, shapes);
            scene = model.checkedDocument(scope);
            valid = !!scene;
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
            var pushed = other.push([model.shapes, model.scene, model.layer, model.frame, model.symbolSlot,
                model.symbolParents]);
            var snapshot = pick.pop();
            model.shapes = snapshot[0];
            model.scene = snapshot[1];
            model.layer = snapshot[2];
            model.frame = snapshot[3];
            model.symbolSlot = snapshot[4];
            model.symbolParents = snapshot[5];
            model.projected = false;
            model.select([]);
            model.change = model.change + 1;
        }
    };
    return model;
};
