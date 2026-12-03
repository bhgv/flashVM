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
    var pick = geometry[0];
    var transform = geometry[1];
    var project = geometry[2];
    var moveNode = geometry[3];
    var arms = geometry[4];
    var reflect = geometry[5];
    return function(job) {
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
                if (!!edit * moved) {
                    var nodeEdit = !(edit[2] - 4);
                    var changes = [];
                    if (nodeEdit) {
                        changes = moveNode(edit, point, project, arms, reflect);
                    }
                    var dense = nodeEdit * !!Math.max(0, edit[0][3].length - 48);
                    if (changes) {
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
                                list[model.selected] = replacement;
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
            }
        }
    };
};
