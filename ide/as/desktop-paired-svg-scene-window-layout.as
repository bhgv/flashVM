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
    var point = _root.desktopCodeLocal(desktopFront.windows.floatingCode, x, y);
    return [Math.round(point.x), Math.round(point.y)];
};


// EN: Clamp this palette to the visible viewport. Movement changes only its clip.
// RU: Удержать палитру в видимой области. Перенос меняет только её клип.
moveDesktopScenePalette = function(palette, x, y, width, height) {
    var left = Math.max(0 - 4096, Math.min(width + 4096, Math.round(x)));
    var top = Math.max(0, Math.min(height * 7 - 24, Math.round(y)));
    if (palette._x != left || palette._y != top) {
        palette._x = left;
        palette._y = top;
        desktopScenePalettesDirty = true;
    }
};


// EN: Record viewport pixels independently of the document's own camera.
// RU: Обновить размеры окна в пикселях независимо от камеры документа.
layoutDesktopScenePalette = function(editor, width, height) {
    var palette = editor.scenePalette;
    palette.viewportWidth = width;
    palette.viewportHeight = height;
    var drawn = _root.paintDesktopSVGScenePanel(editor);
};


// EN: Fit the editor's current palette tab and its visible rows to the viewport.
// RU: Вписать текущую вкладку палитры редактора и её видимые строки в окно.
fitDesktopScenePalette = function(editor) {
    var palette = editor.scenePalette;
    var width = palette.viewportWidth;
    var height = palette.viewportHeight;
    if (!palette.normalWidth) {
        palette.normalWidth = Math.min(408, width - 8);
        palette.layoutHeight = height;
    }
    var wide = Math.min(palette.normalWidth, width - 8);
    var footer = 60;
    var layers = 1;
    var view = editor.frame[9];
    if (view) {
        layers = view[2].length;
    }
    var grid = _root.desktopSVGTimelineGrid(wide - 14, palette.layoutHeight, layers);
    palette.timelineGrid = grid;
    editor.timelineOrigin = Math.min(121 - grid[1], editor.timelineOrigin);
    editor.timelineLayerTop = Math.min(layers - grid[3], editor.timelineLayerTop);
    if (editor.sceneTab == 4) {
        footer = 80;
    }
    if (editor.sceneTab == 5) {
        footer = 100;
    }
    if (editor.sceneTab == 2 && editor.timelineGridMode) {
        footer = footer + desktopSVGTimelineRowHeight * grid[3];
    }
    var list = false;
    if (view) {
        list = _root.desktopSVGSceneList(editor, view);
    }
    if (list) {
        var end = _root.fitDesktopSVGSceneList(editor, view, list, height);
        footer = end + 20;
        if (editor.sceneTab == 3) {
            footer = end + 40;
        }
    }
    palette.sceneFooter = footer;
    var tall = footer + 50;
    if (!!(palette._hitWidth - wide) + !!(palette._hitHeight - tall) + !palette.skin) {
        palette._hitWidth = wide;
        palette._hitHeight = tall;
        palette._dragRasterWidth = wide;
        palette._dragRasterHeight = tall;
        var skin = _root.drawDesktopChromeItem(palette, 1, 1, [0, 0, wide, tall], 4, "", true);
        palette.skin = skin;
        var title = palette.createTextField("title", 2, 12, 4, wide - 28, 19);
        var format = title.getNewTextFormat();
        format.size = 11;
        format.color = 16185078;
        var styled = title.setNewTextFormat(format);
        editor.scenePanelKey = "";
        desktopScenePalettesDirty = true;
    }
    var caption = editor.pane.getInstanceAtDepth(1).text;
    var detail = caption.indexOf(" | ");
    if (detail + 1) {
        caption = caption.substr(0, detail);
    }
    var title = "Scene";
    if (caption) {
        title = "Scene · " + caption;
    }
    if (view[12]) {
        title = "Symbol · " + view[13];
        if (view[14]) {
            title = "MovieClip · " + view[13];
        }
    }
    palette.title.text = title;
    if (!editor.scenePalettePosition) {
        editor.scenePalettePosition = _root.placeNewDesktopScenePalette(editor, wide, tall);
    }
    var position = editor.scenePalettePosition;
    var moved = _root.moveDesktopScenePalette(palette, position[0], position[1], width, height);
};
