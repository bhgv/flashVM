// Copyright (c) 2026 bhgv
// EN: Refresh the overview from already committed FlashVM window positions.
// RU: Обновить обзор по положениям окон, уже применённым во FlashVM.


// EN: Preserve the paired document-to-card mapping, including MDI roots.
// RU: Сохранить соответствие документов карточкам, включая корни MDI.
function refreshDesktopAtlas() {
    desktopAtlasDue = false;
    var rail = desktopFront.getInstanceAtDepth(4);
    var table = _root.desktopLayer(desktopFront, 2);
    var map = rail.item60;
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var id = 88 + slot;
        if (!(slot - 8)) {
            id = 61;
        }
        var card = rail["item" + id];
        if (card) {
            var parent = ("0x" + desktopFrontSources.substr((slot - 1) * 25, 1)) * 1;
            var root = slot;
            if (Math.max(0, parent - 4)) {
                root = 8 + parent;
                if (!(parent - 12)) {
                    root = 28;
                }
            }
            var pane = table["item" + root];
            if (pane._dragRasterKey) {
                var placed = _root.placeDesktopAtlasCard(card, pane, map);
            }
        }
        slot = slot + 1;
    }
    var debug = _root.refreshDesktopDebugMirrors();
    desktopPresentation = desktopPresentation + 1;
    var published = hostInput.publishFrame(desktopPresentation, true);
}
