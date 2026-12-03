// Copyright (c) 2026 bhgv
// EN: Size and position the companion in screen coordinates.
// RU: Задавать размер и положение палитры в экранных координатах.


// EN: Choose an initial position beside the owner where the work area allows.
// RU: Поставить палитру рядом с редактором, если в рабочей области хватает места.
placeNewDesktopScenePalette = function(editor, width, height) {
    var start = [];
    start.x = 0;
    start.y = 0;
    var end = [];
    end.x = editor.pane._hitWidth;
    end.y = editor.pane._hitHeight;
    var mapped = editor.pane.localToGlobal(start);
    var mapped = editor.pane.localToGlobal(end);
    var x = end.x + 8;
    var y = start.y;
    if (Math.max(0, x + width - desktopFrontWidth + 62)) {
        x = start.x - width - 8;
        if (Math.max(0, 82 - x)) {
            x = start.x;
            y = end.y + 8;
            if (Math.max(0, y + height - desktopFrontHeight)) {
                x = desktopFrontWidth - width - 64 - 12 * (editor.slot - 1);
                y = 52 + 18 * (editor.slot - 1);
            }
        }
    }
    return [Math.round(x), Math.round(y)];
};


// EN: Clamp this palette to the visible viewport. Movement changes only its clip.
// RU: Удержать палитру в видимой области. Перенос меняет только её клип.
moveDesktopScenePalette = function(palette, x, y, width, height) {
    var left = Math.max(4, Math.min(width - palette._hitWidth - 4, Math.round(x)));
    var bottom = height - palette._hitHeight - 4;
    var top = Math.max(Math.min(48, bottom), Math.min(bottom, Math.round(y)));
    if (Math.abs(palette._x - left) + Math.abs(palette._y - top)) {
        palette._x = left;
        palette._y = top;
        desktopScenePalettesDirty = true;
    }
};


// EN: Size the companion in screen pixels and share the standard window skin.
// RU: Задать размер палитры в пикселях экрана и применить общий стиль окон.
layoutDesktopScenePalette = function(editor, width, height) {
    var palette = editor.scenePalette;
    var wide = Math.min(408, width - 8);
    var tall = 110;
    if (!!(palette._hitWidth - wide) + !palette.skin) {
        palette._hitWidth = wide;
        palette._hitHeight = tall;
        var skin = _root.drawDesktopChromeItem(palette, 1, 1, [0, 0, wide, tall], 4, "", true);
        palette.skin = skin;
        var title = palette.createTextField("title", 2, 12, 4, wide - 28, 19);
        var format = title.getNewTextFormat();
        format.size = 11;
        format.color = 16185078;
        var styled = title.setNewTextFormat(format);
        var caption = editor.pane.getInstanceAtDepth(1).text;
        var detail = caption.indexOf(" | ");
        if (detail + 1) {
            caption = caption.substr(0, detail);
        }
        title.text = "Scene";
        if (caption) {
            title.text = "Scene · " + caption;
        }
        editor.scenePanelKey = "";
        desktopScenePalettesDirty = true;
    }
    if (!editor.scenePalettePosition) {
        editor.scenePalettePosition = _root.placeNewDesktopScenePalette(editor, wide, tall);
    }
    var position = editor.scenePalettePosition;
    var moved = _root.moveDesktopScenePalette(palette, position[0], position[1], width, height);
    var drawn = _root.paintDesktopSVGScenePanel(editor);
};
