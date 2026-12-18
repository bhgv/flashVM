// Copyright (c) 2026 bhgv
// EN: Describe timeline records for SWL, retaining authoring order.
// RU: Описывать записи таймлайна для SWL, сохраняя порядок редактора.


// EN: Return logical record builders. Numeric operands are in stage pixels.
// RU: Вернуть сборщики логических записей. Числовые координаты заданы в пикселях.
desktopSWFRecords = function() {
    // EN: Place a character or move a retained depth (ID zero). The optional name
    // identifies an instance; the optional center changes the origin of its matrix.
    // RU: Поместить ресурс или сдвинуть прежний слой (ID ноль). Можно задать
    // имя экземпляра и точку начала координат для матрицы.
    var place = function(id, depth, transform, name, center) {
        if (center) {
            transform = [transform[0], transform[1], transform[2], transform[3],
                transform[4] - center[0], transform[5] - center[1]];
        }
        if (!name) {
            name = "~";
        }
        return "P " + id + " " + depth + " " + transform.join(" ") + " " + name;
    };

    // EN: Make a single-frame sprite from already defined children.
    // RU: Составить однокадровый спрайт из ранее определённых ресурсов.
    var sprite = function(id, parts) {
        var lines = ["T " + id + " 1"];
        var at = 0;
        while (Math.max(0, parts.length - at)) {
            var child = parts[at];
            var added = lines.push(place(child[0], at + 1, child[1], child[2]));
            at = at + 1;
        }
        var closed = lines.push("F", "E");
        return lines.join("\n");
    };

    // EN: Describe a button release targeted to the indicated ancestor and frame.
    // RU: Описать переход по отпусканию кнопки к кадру и предку.
    var button = function(id, child, target, parents) {
        return "H " + id + " " + child + " " + target + " " + parents;
    };
    return [place, sprite, button];
};
