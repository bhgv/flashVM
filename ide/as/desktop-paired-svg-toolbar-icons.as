// Copyright (c) 2026 bhgv
// EN: Draw original line icons for SVG editor tools and construction controls.
// RU: Рисовать оригинальные линейные значки инструментов и разметки SVG.


// EN: Install compact 12-unit strokes, indexed by existing editor command ID.
// RU: Подключить штрихи в 12 единицах по штатным номерам команд.
desktopSVGToolIcons = [];
desktopSVGToolIcons[18] = "2,1,2,11,5,8,7,11,9,10,7,7,11,6,2,1";
desktopSVGToolIcons[19] = "2,10,3,4,9,2,10,8,2,10|1,9,3,9,3,11,1,11,1,9|8,1,10,1,10,3,8,3,8,1";
desktopSVGToolIcons[1] = "4,7,9,1,11,2,10,5,6,9,4,7|4,7,2,8,2,10,1,11,4,11,6,9";
desktopSVGToolIcons[16] = "6,1,11,6,8,9,4,9,1,11,3,7,3,4,6,1|6,4,7,5,6,6,5,5,6,4|4,9,2,11";
desktopSVGToolIcons[2] = "1,2,11,2,11,10,1,10,1,2";
desktopSVGToolIcons[3] = "1,6,2,3,5,2,8,2,11,4,11,8,8,10,5,10,2,9,1,6";
desktopSVGToolIcons[4] = "1,10,11,2|1,9,1,11|11,1,11,3";
desktopSVGToolIcons[5] = "4,2,1,5,4,8|1,5,8,5,10,6,11,8,10,10,8,11";
desktopSVGToolIcons[6] = "8,2,11,5,8,8|11,5,4,5,2,6,1,8,2,10,4,11";
desktopSVGToolIcons[7] = "2,6,10,6";
desktopSVGToolIcons[8] = "2,6,10,6|6,2,6,10";
desktopSVGToolIcons[15] = "6,2,10,6,6,10,2,6,6,2|3,6,9,6|10,9,11,11";
desktopSVGToolIcons[17] = "2,2,2,10,10,10,10,2,2,2|4,6,5,8,8,4";
desktopSVGToolIcons[24] = "1,10,4,5,10,2|7,7,7,11|5,9,9,9";
desktopSVGToolIcons[25] = "1,10,4,5,10,2|5,9,10,9";
desktopSVGToolIcons[26] = "1,2,4,6,11,10|1,10,4,6,11,2|1,1,1,3|1,9,1,11";
desktopSVGToolIcons[27] = "1,4,4,4,8,8,11,8|2,9,4,9,8,3,10,3";
desktopSVGToolIcons[28] = "1,10,11,2|1,8,1,11|11,1,11,4";
desktopSVGToolIcons[29] = "1,10,2,6,5,5,8,6,11,2|1,8,1,11|11,1,11,4";
desktopSVGToolIcons[30] = "1,9,6,3,11,9|6,2,7,3,6,4,5,3,6,2";
desktopSVGToolIcons[31] = "1,9,3,5,6,4,9,5,11,9|3,3,9,3";
desktopSVGToolIcons[32] = "1,9,3,5,6,4,9,5,11,9|2,3,10,3|2,2,2,4|10,2,10,4";
desktopSVGToolIcons[33] = "1,3,8,3,11,6,8,9,1,9,1,3|8,6,9,6";
desktopSVGToolIcons[34] = "1,10,4,3,8,8,11,2|1,9,1,11|4,2,4,4|11,1,11,3";
desktopSVGToolIcons[96] = "1,3,1,8,3,10,6,10,8,8,8,3|1,3,3,3,3,7,4,8,5,8,6,7,6,3,8,3|11,1,11,11";
desktopSVGToolIcons[97] = "1,3,1,8,3,10,6,10,8,8,8,3|1,3,3,3,3,7,4,8,5,8,6,7,6,3,8,3|10,5,12,5,12,7,10,7,10,5";
desktopSVGToolIcons[98] = "6,1,6,11|1,6,11,6|4,4,8,4,8,8,4,8,4,4";
desktopSVGToolIcons[100] = "1,2,8,2,8,7,1,7,1,2|4,5,11,5,11,10,4,10,4,5";


// EN: Draw a command glyph centered in a borrowed button with a uniform stroke.
// RU: Нарисовать значок команды одинаковой толщиной по центру кнопки.
paintDesktopSVGToolIcon = function(button, command, box, color) {
    var definition = desktopSVGToolIcons[command];
    if (definition) {
        var lines = definition.split("|");
        var size = Math.max(1, Math.min(15, Math.min(box[2], box[3]) - 4));
        var x = box[0] + (box[2] - size) / 2;
        var y = box[1] + (box[3] - size) / 2;
        var draw = button.lineStyle(1, color, 100);
        var row = 0;
        while (Math.max(0, lines.length - row)) {
            var points = lines[row].split(",");
            draw = button.moveTo(x + points[0] * size / 12, y + points[1] * size / 12);
            var at = 2;
            while (Math.max(0, points.length - at)) {
                draw = button.lineTo(x + points[at] * size / 12, y + points[at + 1] * size / 12);
                at = at + 2;
            }
            row = row + 1;
        }
        draw = button.lineStyle();
    }
};
