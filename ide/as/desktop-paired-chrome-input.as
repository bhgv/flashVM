// Copyright (c) 2026 bhgv
// EN: Route copied pointer transitions ahead of document I/O.
// RU: Направлять копии событий указателя до обмена с документом.

function routeDesktopChrome(kind, code, phase, x, y) {
    var mouse = !(kind - 2);
    var touch = !(kind - 8);
    var down = mouse * !(phase - 2) + touch * !(phase - 1);
    var motion = mouse * !(phase - 1) + touch * !(phase - 2);
    var up = !(phase - 3);
    var hit = ("0x" + desktopPointerId) * 1;
    var consumed = _root.continueDesktopChrome(kind, code, down, motion, up, x, y, hit);
    var fixed = desktopFront.getInstanceAtDepth(desktopDialogLayerDepth);
    var dialog = fixed.item57 || fixed.item151 || _root.desktopLayer(desktopFront, 5).item55;
    if (!consumed * !dialog) {
        consumed = _root.beginDesktopChrome(kind, code, down, x, y, hit);
    }
    if (consumed) {
        consumed = hostInput.accept();
    }
    return consumed;
}
