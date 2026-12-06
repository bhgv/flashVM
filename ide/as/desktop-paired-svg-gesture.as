// Copyright (c) 2026 bhgv
// EN: Interpret toolbar, keyboard and camera commands in the SVG thread.
// RU: Разбирать команды палитры, клавиатуры и камеры в потоке SVG.


// EN: Apply each ordered point to the current tool and retain the press origin.
// RU: Применить отложенную точку текущим инструментом, сохраняя начало жеста.
desktopSVGGesture = function(model, primitives, camera, geometry) {
    var figure = primitives[0];
    var insert = primitives[1];
    var line = primitives[3];
    var zoomFrame = camera[1];
    var pick = geometry[0][0];
    var marquee = geometry[0][1];
    var transform = geometry[1];
    var project = geometry[2];
    var moveNode = geometry[3];
    var arms = geometry[4];
    var reflect = geometry[5];
    var pen = geometry[6];


    // EN: Move the selected anchors from the same press-time baseline.
    // RU: Переместить выбранные узлы из общего снимка на момент нажатия.
    var nodeChanges = function(edit, point) {
        var changes = moveNode(edit, point, project, arms, reflect);
        var marks = model.anchors;
        if (!(edit[6] - 1) * Math.max(0, marks.length - 1)) {
            var at = 0;
            var single = edit.slice();
            changes = [];
            while (!!changes * Math.max(0, marks.length - at)) {
                single[5] = marks[at];
                var part = moveNode(single, point, project, arms, reflect);
                if (part) {
                    changes = changes.concat(part);
                } else {
                    changes = false;
                }
                at = at + 1;
            }
        }
        return changes;
    };


    // EN: Transform every selected object in one transaction on release. During
    // a drag show the shared transform frame without serializing every path.
    // RU: Преобразовать всё выделение одной правкой при отпускании. При движении
    // показывать общую рамку без сериализации всех контуров.
    var groupDrag = function(edit, point, release) {
        var indices = edit[7];
        var box = model.selectionBounds(indices);
        var from = edit[1];
        if (!(edit[2] - 1)) {
            point = [Math.max(from[0] - 4000 - box[0], Math.min(from[0] + 5000 - box[2], point[0])),
                Math.max(from[1] - 2400 - box[1], Math.min(from[1] + 3000 - box[3], point[1]))];
        }
        var base = edit.slice();
        if (release) {
            var list = model.shapes.slice();
            var at = 0;
            var valid = true;
            while (valid * Math.max(0, indices.length - at)) {
                var index = indices[at];
                base[0] = model.shapes[index];
                list[index] = transform(base, point, project, []);
                valid = !!list[index];
                at = at + 1;
            }
            if (valid) {
                var committed = model.commit(list);
            } else {
                model.sceneError = "Keep the whole selection within the page.";
            }
        } else {
            base[0] = figure(2, [box[0], box[1]], [box[2], box[3]]);
            base[0][0] = 3198719;
            base[0][2] = false;
            model.draft = transform(base, point, project, []);
            if (model.draft) {
                model.draft.outline = true;
            }
        }
    };

    // EN/RU: Reduce standard point gestures / Обработать штатный жест указателя.
    var pointer = function(job) {
        var phase = job[2];
        var point = [job[3], job[4]];
        var tool = model.tool;
        var selecting = !(tool - 6) + !(tool - 7);
        model.movingNode = false;
        if (!(phase - 1)) {
            model.origin = point;
            if (selecting) {
                pick(point, job[5], job[6]);
            }
        }
        if (!!model.origin * (phase - 1)) {
            var start = model.origin;
            var moved = Math.abs(start[0] - point[0]) + Math.abs(start[1] - point[1]);
            var release = !(phase - 3);
            model.draft = false;
            if (selecting) {
                var edit = model.edit;
                if (!!model.marquee * moved) {
                    marquee(start, point);
                    if (!release) {
                        model.draft = figure(2, start, point);
                        model.draft[0] = 3198719;
                        model.draft[2] = false;
                        model.draft.outline = true;
                    }
                }
                if (!!edit * moved) {
                    var nodeEdit = !(edit[2] - 4);
                    var group = !!Math.max(0, edit[7].length - 1);
                    var changes = [];
                    if (nodeEdit) {
                        changes = nodeChanges(edit, point);
                    }
                    var dense = nodeEdit * !!Math.max(0, edit[0][3].length - 48);
                    if (group) {
                        groupDrag(edit, point, release);
                    }
                    if (!!changes * !group) {
                        if (!release * nodeEdit * (dense + Math.max(0, changes.length - 1))) {
                            // EN/RU: Preview just the moved markers on dense paths / Показать ручки сложного контура.
                            var markers = [];
                            var at = 0;
                            while (Math.max(0, changes.length - at)) {
                                var marker = markers.push(changes[at][2], changes[at][3]);
                                at = at + 1;
                            }
                            model.movingNode = markers;
                        }
                        if (release + !dense) {
                            var replacement = transform(edit, point, project, changes);
                            if (release) {
                                var list = model.shapes.slice();
                                var target = model.selected;
                                if (edit[7].length) {
                                    target = edit[7][0];
                                }
                                list[target] = replacement;
                                var applied = model.commit(list);
                            } else {
                                model.draft = replacement;
                            }
                        }
                    }
                }
            } else {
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
            }
            if (release) {
                model.edit = false;
                model.origin = false;
                model.marquee = false;
            }
        }
    };

    return function(job) {
        if (!(model.tool - 9)) {
            pen(job[2], [job[3], job[4]], job[5]);
        } else {
            pointer(job);
        }
    };
};
