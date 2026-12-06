// Copyright (c) 2026 bhgv
// EN: Map ordinary pointer events using the published drawing and parent geometry.
// RU: Преобразовать события указателя по опубликованной геометрии рисунка и родителя.


// EN: Use the same fit, parent and table transform as the committed canvas.
// Return a packed Dis Draw offset for a point on its 1000-by-600 logical page.
// RU: Использовать масштаб, родителя и преобразование стола показанного холста.
// Вернуть смещение Dis Draw для точки на логической странице 1000 на 600.
function placeDesktopVectorPointer() {
    var paper = desktopPointerPane.getInstanceAtDepth(8);
    desktopVectorPointerInside = false;
    if (paper) {
        var point = [];
        point.x = desktopPointerX;
        point.y = desktopPointerY;
        var mapped = desktopPointerPane.globalToLocal(point);
        desktopVectorPointerScale = desktopPointerPane._vectorScale;
        desktopVectorMouseX = point.x - paper._x;
        desktopVectorMouseY = point.y - paper._y;
        var editor = desktopPointerPane._desktopVector;
        if (editor) {
            var contact = _root.mapDesktopSVGPointer(editor, desktopPointerX, desktopPointerY);
            desktopPointerScale = contact[3];
            desktopVectorPointerInside = contact[0];
            if (contact[0]) {
                desktopPointerOffset = contact[1] + 4000 + 9001 * (contact[2] + 2400);
            }
        } else {
            if (!(Math.max(0, 0 - desktopVectorMouseX) +
                Math.max(0, desktopVectorMouseX - 1000 * desktopVectorPointerScale) +
                Math.max(0, 0 - desktopVectorMouseY) +
                Math.max(0, desktopVectorMouseY - 600 * desktopVectorPointerScale))) {
                desktopVectorUnprojected = _root.unprojectDesktopVectorPointer();
            }
        }
    }
}
