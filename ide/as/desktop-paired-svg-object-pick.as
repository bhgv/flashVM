// Copyright (c) 2026 bhgv
// EN: Choose object transforms, selection and marquee from pointer presses.
// RU: Выбирать преобразование, выделение и рамку по нажатиям указателя.


// EN: Bind the private model to artwork picking, hit radius and shared handle geometry.
// RU: Связать частную модель с выбором фигур, радиусом попадания и общей геометрией ручек.
desktopSVGObjectPick = function(model, candidate, near, rotationHandle) {
    // EN: Pick a transform or marquee at page point p with search radius and modifier control.
    // Unit is the scale of the painted handles in page units per pixel.
    // RU: Выбрать преобразование или рамку в точке p с радиусом поиска и модификатором control.
    // Unit задаёт масштаб нарисованных ручек в единицах листа на пиксель.
    return function(p, radius, control, unit) {
        var indices = model.picked();
        var picked = 0 - 1;
        var mode = 1;
        var center = [0, 0];
        var handle = [0, 0];
        var box = false;
        model.pivotDraft = false;
        if (indices.length * !control) {
            box = model.selectionBounds(indices);
            center = [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2];
            var pivot = false;
            var grip = Math.max(1, 6 * unit);
            if (!(indices.length - 1)) {
                center = model.rotationCenter(model.shapes[model.selected], box);
                pivot = center;
                if (near(p, center[0], center[1], grip)) {
                    model.pivotMode = true;
                    picked = model.selected;
                    mode = 5;
                } else {
                    model.pivotMode = false;
                }
            }
            var middleX = (box[0] + box[2]) / 2;
            var middleY = (box[1] + box[3]) / 2;
            var x = box[0];
            var y = box[1];
            if (Math.max(0, p[0] - middleX)) {
                x = box[2];
            }
            if (Math.max(0, p[1] - middleY)) {
                y = box[3];
            }
            // EN: Keep the larger outline hit area from swallowing the interior drag area.
            // RU: Не захватывать область переноса широким допуском выбора контура.
            if ((mode - 5) * near(p, x, y, Math.min(radius, grip))) {
                handle = [box[0] + box[2] - x, box[1] + box[3] - y];
                picked = model.selected;
                mode = 2;
            }
            var knob = rotationHandle(box, pivot, unit);
            if ((mode - 5) * near(p, knob[0], knob[1], grip)) {
                picked = model.selected;
                mode = 3;
            }
        }
        if (!(picked + 1)) {
            picked = candidate(p, radius);
        }
        if (picked + 1) {
            var member = model.selectionIndex(indices, picked);
            if (control) {
                var toggled = indices.slice();
                if (member + 1) {
                    var removed = toggled.splice(member, 1);
                } else {
                    var added = toggled.push(picked);
                }
                model.select(toggled);
            } else {
                if (!(member + 1)) {
                    indices = [picked];
                    model.select(indices);
                    box = false;
                }
                if (!(mode - 1)) {
                    if (!box) {
                        box = model.selectionBounds(indices);
                    }
                    center = [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2];
                }
                model.edit = [model.shapes[picked], p, mode, center, handle, 0 - 1, 1, indices];
                model.edit[8] = box;
            }
        } else {
            if (!control) {
                indices = [];
                model.select(indices);
            }
            model.marquee = [indices, false];
        }
    };
};
