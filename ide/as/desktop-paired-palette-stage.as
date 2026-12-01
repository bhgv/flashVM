// Copyright (c) 2026 bhgv
// EN: Stage and publish drawer and toolbar changes on a retained desktop scene.
// RU: Подготовить и показать изменения палитры на существующей сцене desktop.


// EN: Draw one checked drawer item into the hidden clip. Save toolbar records
// for the commit because their MovieClips belong to the displayed right rail.
// update is the current staged palette; desktopWire carries one complete item.
// RU: Нарисовать проверенный элемент в скрытой палитре. Записи кнопок сохранить
// до публикации, поскольку их MovieClip принадлежат показанной правой панели.
// update — готовящаяся палитра, desktopWire содержит один элемент целиком.
function stageDesktopPaletteItem(update) {
    var item = ("0x" + desktopWire.substr(37, 8)) * 1;
    var parent = ("0x" + desktopWire.substr(53, 8)) * 1;
    var identity = "|" + item + "|";
    if (update.valid * !desktopWire.substr(29, 8).indexOf(update.ticket) *
        !(desktopWire.substr(117, 8).length - 8) * Math.max(0, update.count - update.seen) *
        !(update.ids.indexOf(identity) + 1)) {
        if (!(parent - 4) * _root.isDesktopPaletteItem(item, desktopWire)) {
            var paletteCommand = !(Math.max(72, item) - item) * !(Math.min(87, item) - item);
            var paletteArtKey = desktopWire.substr(77, 24);
            var paletteButtonArt = false;
            if (paletteCommand * !(!update.art) * !paletteArtKey.indexOf(update.artKey)) {
                paletteButtonArt = update.art;
            }
            var painted = _root.drawDesktopItem(update.clip, update.seen + 1, paletteButtonArt);
            paletteButtonArt = false;
            if (paletteCommand * !update.art) {
                update.art = desktopPane;
                update.artKey = paletteArtKey;
            }
        } else {
            var rail = desktopFront.getInstanceAtDepth(4);
            if (!(parent - 3) * (desktopPaletteButtons.indexOf(identity) + 1) *
                !(!rail["item" + item]) * Math.max(0, 2 - update.buttons.length)) {
                var stored = update.buttons.push(desktopWire);
            } else {
                update.valid = false;
            }
            rail = false;
        }
        update.ids = update.ids + item + "|";
        update.seen = update.seen + 1;
    } else {
        update.valid = false;
    }
}
