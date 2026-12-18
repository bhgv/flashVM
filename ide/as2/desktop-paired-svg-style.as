// Copyright (c) 2026 bhgv
// EN: Validate object appearance edits and commit one immutable selection.
// RU: Проверять оформление фигур и менять выделение одной правкой.


// EN: Install the field codec for fill, stroke, width, opacity and gradient.
// RU: Подключить поле заливки, обводки, толщины, непрозрачности и градиента.
desktopSVGStyle = function(model) {
    // EN/RU: Format an RGB24 value / Записать цвет RGB24.
    var colorText = function(color) {
        return "#" + ("000000" + color.toString(16)).substr(0 - 6);
    };


    // EN: Accept six hexadecimal digits, with none representing no paint.
    // RU: Принять шесть шестнадцатеричных цифр либо none для отсутствия цвета.
    var color = function(text) {
        var result = 0 - 2;
        if (!(text.length - 7) * !text.indexOf("#")) {
            var raw = text.substr(1).toLowerCase();
            var digits = "0123456789abcdef";
            var at = 0;
            var valid = true;
            while (valid * Math.max(0, raw.length - at)) {
                valid = !!(digits.indexOf(raw.substr(at, 1)) + 1);
                at = at + 1;
            }
            if (valid) {
                result = ("0x" + raw) * 1;
            }
        }
        if (!(text.length - 4) * !text.indexOf("none")) {
            result = 0 - 1;
        }
        return result;
    };


    // EN: Describe the selected path without changing authored values.
    // RU: Вернуть описание выбранной фигуры без изменения документа.
    model.styleText = function(shape) {
        var style = shape[9];
        var fill = "none";
        var stroke = "none";
        var gradient = "none";
        if (shape[2]) {
            fill = colorText(shape[0]);
        }
        if (shape[1]) {
            stroke = colorText(shape[0]);
        }
        if (!style) {
            style = [shape[0], 100, 100, 0 - 1];
        }
        if (shape[1]) {
            stroke = colorText(style[0]);
        }
        if (style[3] + 1) {
            gradient = colorText(style[3]);
        }
        return [fill, stroke, Math.max(1, shape[1]), style[1], style[2], gradient].join(",");
    };


    // EN: Apply checked appearance values to the immutable selection or report
    // a field error. Identity guards prevent committing into a changed selection.
    // RU: Применить проверенное оформление к выделению либо вернуть ошибку поля.
    // Проверка ID защищает от изменений в сменившемся выделении.
    model.putStyle = function(identity, text) {
        var fields = text.split(" ").join("").split(",");
        var fill = color(fields[0]);
        var stroke = color(fields[1]);
        var width = fields[2] * 1;
        var fillAlpha = fields[3] * 1;
        var strokeAlpha = fields[4] * 1;
        var gradient = color(fields[5]);
        var selected = model.picked();
        var outside = Math.max(0, 1 - width) + Math.max(0, width - 32) + Math.max(0, 0 - fillAlpha) +
            Math.max(0, fillAlpha - 100) + Math.max(0, 0 - strokeAlpha) + Math.max(0, strokeAlpha - 100);
        var valid = !(fields.length - 6) * !!selected.length * !(model.shapes[model.selected][5] - identity) *
            Math.max(0, fill + 2) * Math.max(0, stroke + 2) * Math.max(0, gradient + 2) *
            !!(fill + stroke + 2) * (fill + 1 + !(gradient + 1)) *
            !!fields[2].length * !!fields[3].length * !!fields[4].length *
            !outside *
            !(width - Math.floor(width)) * !(fillAlpha - Math.floor(fillAlpha)) * !(strokeAlpha - Math.floor(strokeAlpha));
        var list = model.shapes.slice();
        var at = 0;
        while (valid * Math.max(0, selected.length - at)) {
            var index = selected[at];
            var shape = list[index].slice();
            valid = !shape[7];
            shape[2] = !!(fill + 1);
            shape[0] = fill * shape[2] + stroke * !shape[2];
            shape[1] = width * !!(stroke + 1);
            shape[5] = 0;
            shape[9] = [Math.max(0, stroke), fillAlpha, strokeAlpha, gradient];
            list[index] = shape;
            at = at + 1;
        }
        var error = "Use #RRGGBB or none, width 1–32 and opacity 0–100.";
        if (valid) {
            if (model.commit(list)) {
                error = "";
            } else {
                error = model.sceneError;
            }
        }
        return error;
    };
};
