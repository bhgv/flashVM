// Copyright (c) 2026 bhgv
// EN: Capture one authored key and retime it on the owner-local timeline grid.
// RU: Захватывать один авторский ключ и переносить его по сетке таймлайна.


// EN: Test whether this copied layer view contains the exact frame number.
// RU: Проверить точный номер ключа в скопированном представлении слоя.
desktopSVGTimelineHasKey = function(layer, frame) {
    return !!(("," + layer[2].join(",") + ",").indexOf("," + frame + ",") + 1);
};


// EN: Keep the pressed key and its document revision on the pointer contact.
// Ctrl is sampled on the original press, before later keyboard or mouse events.
// RU: Сохранить на захвате нажатый ключ и его ревизию. Состояние Ctrl берётся
// из первого нажатия до последующих событий клавиатуры или мыши.
captureDesktopSVGKeyDrag = function(editor, contact, target, x) {
    var layer = editor.frame[9][2][target[0]];
    if (Math.max(0, contact.command - 256) * _root.desktopSVGTimelineHasKey(layer, target[1])) {
        contact.keyFrame = target[1];                // EN/RU: Source frame / исходный кадр.
        contact.keyRevision = editor.frame[6];       // EN/RU: Authored revision / ревизия документа.
        contact.copyKey = !!hostInput.get("control"); // EN/RU: Copy on drop / копирование.
        contact.keyPressX = x;                       // EN/RU: Screen x at press / экранный x нажатия.
        contact.keyPageSide = 0;                     // EN/RU: Edge for page repeat / край пролистывания.
    }
};


// EN: Return the pressed layer's current grid row in palette coordinates,
// [left, top, cellWidth, columns]. An empty result means the row is clipped.
// RU: Вернуть строку захваченного слоя в координатах палитры,
// [левый край, верх, ширина ячейки, число столбцов]. Пустой ответ означает обрезку.
desktopSVGKeyDragRow = function(editor, layer) {
    var palette = editor.scenePalette;
    var panel = palette.controls;
    var grid = palette.timelineGrid;
    var layers = editor.frame[9][2].length;
    var row = layers - 1 - editor.timelineLayerTop - layer;
    var box = false;
    if (Math.max(0, row + 1) * Math.max(0, grid[3] - row)) {
        box = [panel._x + grid[0], panel._y + 40 + row * desktopSVGTimelineRowHeight, grid[2], grid[1]];
    }
    return box;
};


// EN: Repeat page turns while a captured pointer rests beside its layer row.
// The contact's timer advances the owner-local ruler.
// RU: Перелистывать шкалу, пока указатель удерживается у края дорожки.
// Таймер захвата перемещает шкалу в интерфейсе владельца.
scheduleDesktopSVGKeyPage = function(editor, contact) {
    contact.keyPageTimer = setTimeout(function() {
        contact.keyPageTimer = false;
        if (contact.keyPageSide * !contact.keyCancelled * !editor.closed * !!editor.scenePalette._visible *
            !(editor.sceneTab - 2) * !(editor.frame[6] - contact.keyRevision) *
            !editor.frameDraft * !editor.sceneTesting) {
            if (_root.pageDesktopSVGTimeline(editor, contact.keyPageSide)) {
                var drawn = _root.paintDesktopSVGScenePanel(editor);
                var shown = _root.presentDesktopEditor();
                var next = _root.scheduleDesktopSVGKeyPage(editor, contact);
            }
        }
    }, 350);
};


// EN: Change the contact's paging edge, releasing any previous timer.
// RU: Сменить край пролистывания для захвата и освободить прежний таймер.
setDesktopSVGKeyPage = function(editor, contact, side) {
    if (side - contact.keyPageSide) {
        if (contact.keyPageTimer) {
            var cleared = clearTimeout(contact.keyPageTimer);
            contact.keyPageTimer = false;
        }
        contact.keyPageSide = side;
        if (side) {
            var scheduled = _root.scheduleDesktopSVGKeyPage(editor, contact);
        }
    }
};


// EN: Cancel the owning editor's feedback and timer, retaining its release capture.
// RU: Снять рамку и таймер редактора-владельца, сохранив захват отпускания.
cancelDesktopSVGKeyDrag = function(editor, contact) {
    if (!!contact.keyFrame * !contact.keyCancelled * !(editor.slot - contact[0].slot)) {
        contact.keyCancelled = true;
        var stopped = _root.setDesktopSVGKeyPage(editor, contact, 0);
        var hidden = _root.showDesktopSVGKeyDrop(editor, false);
    }
};


// EN: Resolve screen x/y on the captured track of the owner palette. Preview a
// move or send a single ordered drop for the worker to validate on release.
// RU: Найти назначение по экранным x/y на захваченной дорожке своей палитры.
// Показать рамку или отправить одну операцию потоку при отпускании для проверки.
moveDesktopSVGKeyDrag = function(editor, contact, x, y, release, overPalette) {
    if (Math.max(0, Math.abs(x - contact.keyPressX) - 3)) {
        contact.keyMoved = true;
    }
    var box = false;
    var side = 0;
    var target = 0;
    var palette = editor.scenePalette;
    var row = _root.desktopSVGKeyDragRow(editor, contact.layer);
    var localX = x - palette._x;
    var localY = y - palette._y;
    var height = desktopSVGTimelineRowHeight - 1;
    if (contact.keyMoved * overPalette * !!row * !Math.max(0, row[1] - localY) *
        Math.max(0, row[1] + height - localY)) {
        var column = Math.floor((localX - row[0]) / row[2]);
        if (Math.max(0, column + 1) * Math.max(0, row[3] - column)) {
            var frame = editor.timelineOrigin + column;
            if (frame - contact.keyFrame) {
                target = frame;
                var layer = editor.frame[9][2][contact.layer];
                var allowed = !(_root.desktopSVGTimelineHasKey(layer, frame) +
                    !(contact.keyFrame - 1) * !contact.copyKey + !!(editor.frame[6] - contact.keyRevision));
                box = [row[0] + column * row[2], row[1], Math.max(1, row[2] - 2), height, allowed];
            }
        } else {
            if (Math.max(0, row[0] - localX) * !Math.max(0, row[0] - 18 - localX)) {
                side = 0 - 1;
            }
            if (!Math.max(0, row[0] + row[2] * row[3] - localX)) {
                side = 1;
            }
        }
    }
    if (release) {
        var cleared = _root.cancelDesktopSVGKeyDrag(editor, contact);
        if (target) {
            var queued = _root.queueDesktopScene(editor, "retimeKey",
                [contact.layer, contact.keyFrame, target, contact.copyKey, contact.keyRevision]);
        }
    } else {
        var shown = _root.showDesktopSVGKeyDrop(editor, box);
        var paged = _root.setDesktopSVGKeyPage(editor, contact, side);
    }
};
