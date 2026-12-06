// Copyright (c) 2026 bhgv
// EN: Place each SVG editor's palette in the desktop's floating window layer.
// RU: Размещать палитру каждого SVG-редактора в плавающем слое desktop.


// EN: Return the layer above document windows and below menus and dialogs.
// RU: Вернуть слой выше окон документов и ниже меню и диалогов.
desktopScenePaletteLayer = function() {
    return desktopFront.windows.floatingCode;
};


// EN: Test the SVG pane and its containing window, including a hidden shelf item.
// RU: Проверить видимость SVG-панели и её окна, в том числе при сворачивании на полку.
desktopSceneOwnerVisible = function(pane) {
    var shown = !!pane;
    while (shown * !!pane) {
        shown = !!pane._visible;
        pane = pane._parent;
    }
    return shown;
};


// EN: Remove exactly the old clip. Keep the saved position across scene commits.
// RU: Удалить именно старый клип. Сохранить положение при смене снимка desktop.
removeDesktopScenePalette = function(editor) {
    var palette = editor.scenePalette;
    if (palette) {
        var cancelled = _root.cancelDesktopSVGKeyDrag(editor, desktopScenePaletteContact);
        editor.scenePalette = false;
        var removed = palette.removeMovieClip();
        desktopScenePalettesDirty = true;
    }
};


// EN: Attach a companion to a newly committed visible SVG window generation.
// RU: Присоединить палитру к новому опубликованному поколению видимого SVG-окна.
bindDesktopScenePalette = function(editor) {
    var removed = _root.removeDesktopScenePalette(editor);
    if (_root.desktopSceneOwnerVisible(editor.pane)) {
        var layer = _root.desktopScenePaletteLayer();
        var palette = layer.createEmptyMovieClip("scene" + editor.slot, Math.max(1, layer.getNextHighestDepth()));
        palette._desktopSceneOwner = editor;
        palette._dragRasterKey = 16384 + editor.slot;
        palette._dragRasterHeader = 24;
        editor.scenePalette = palette;
        var updated = _root.layoutDesktopScenePalette(editor, desktopFrontWidth, desktopFrontHeight);
    }
};


// EN: Keep the focused editor's palette in front of other companions.
// RU: Показать палитру активного редактора над другими палитрами.
raiseDesktopScenePalette = function(editor) {
    var palette = editor.scenePalette;
    var changed = false;
    if (palette) {
        var depth = palette._parent.getNextHighestDepth();
        if (Math.max(0, depth - palette.getDepth() - 1)) {
            var raised = palette.swapDepths(depth);
            desktopScenePalettesDirty = true;
            changed = true;
        }
    }
    return changed;
};


// EN: Keep palettes in view during a native viewport resize, before Dis replies.
// RU: Удержать палитры в видимой области при изменении окна до ответа Dis.
resizeDesktopScenePalettes = function(width, height) {
    if (desktopLibraryRemoval) {
        var review = _root.paintDesktopLibraryRemoval(desktopLibraryRemoval, width, height);
    }
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var editor = desktopSVG[slot];
        if (editor.scenePalette) {
            var cancelled = _root.cancelDesktopSVGKeyDrag(editor, desktopScenePaletteContact);
            var updated = _root.layoutDesktopScenePalette(editor, width, height);
        }
        if (editor) {
            var resized = _root.bindDesktopClipWindows(editor, width, height);
        }
        slot = slot + 1;
    }
};


// EN: Hide a companion whenever a local shelf drop hides its document window.
// RU: Скрыть палитру, если локальное перемещение на полку скрыло её окно.
syncDesktopScenePaletteVisibility = function() {
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var editor = desktopSVG[slot];
        var palette = editor.scenePalette;
        if (palette) {
            var visible = _root.desktopSceneOwnerVisible(editor.pane);
            if (visible - palette._visible) {
                palette._visible = visible;
                desktopScenePalettesDirty = true;
            }
        }
        slot = slot + 1;
    }
};
