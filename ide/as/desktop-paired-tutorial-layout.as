// Copyright (c) 2026 bhgv
// EN: Lay out the selected Markdown lesson in locally measured pages.
// RU: Разложить выбранный урок Markdown по страницам локального окна.


// EN: Draw an owned text block or measure it for pagination.
// RU: Нарисовать текстовый блок либо измерить его для разбивки на страницы.
desktopTutorialText = function(owner, depth, width, text, size, color) {
    var label = owner.createTextField("label" + depth, depth, 0, 0, width, 2048);
    var style = label.getNewTextFormat();
    style.size = size;
    style.color = color;
    var formatted = label.setNewTextFormat(style);
    label.wordWrap = true;
    label.multiline = true;
    label.text = text;
    return label;
};


// EN: Keep the diagram and complete steps on readable pages of a small MDI pane.
// RU: Разложить схему и целые шаги по читаемым страницам небольшого окна MDI.
paintDesktopTutorialLesson = function(page, lesson, width, available, current, language) {
    var blocks = lesson[2 + language];
    var chart = lesson[4];
    var position = 0;
    var number = 0;
    var at = 0;
    var depth = 1;
    var one = _root.desktopTutorialText(page, depth, width, lesson[language], 14, 2243697);
    one._height = Math.ceil(one.textHeight) + 5;
    one._visible = !current;
    position = one._height + 5;
    var maxScale = Math.min(1, width / chart[0]);
    var scale = Math.min(maxScale, Math.max(20, available - position - 8) / chart[1]);
    if (!current) {
        var drawn = _root.drawDesktopTutorialImage(page, chart, position, scale);
    }
    position = position + Math.ceil(chart[1] * scale) + 8;
    while (Math.max(0, blocks.length - at)) {
        var block = blocks[at];
        if (!block[0].indexOf("text")) {
            var lines = block[1].split("\n");
            var line = 0;
            while (Math.max(0, lines.length - line)) {
                depth = depth + 1;
                var label = _root.desktopTutorialText(page, depth, width, lines[line], 12, 1449801);
                var height = Math.max(18, Math.ceil(label.textHeight) + 5);
                if (position * Math.max(0, position + height - available)) {
                    position = 0;
                    number = number + 1;
                }
                label._y = position;
                label._height = Math.min(height, available);
                label._visible = !(number - current);
                position = position + height + 4;
                line = line + 1;
            }
        }
        at = at + 1;
    }
    return number + 1;
};
