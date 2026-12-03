// Copyright (c) 2026 bhgv
// EN: Resolve the frontmost child of one layer and descend through any MDI root.
// RU: Найти передний элемент слоя и при необходимости пройти в корень MDI.


// EN: Leave the current result empty when this layer has no item at the point.
// RU: Оставить результат пустым, если в этой точке слой не содержит элементов.
function pickDesktopLayer() {
    if (!desktopPointerPane) {
        desktopPointerLayer = _root.desktopLayer(desktopFront, desktopPointerLayerDepth);
        if (!(desktopPointerLayerDepth - desktopPaletteLayerDepth)) {
            desktopPointerLayer = desktopPointerLayer.getInstanceAtDepth(desktopFrontPaletteDepth);
            if (desktopLocalChrome * !desktopMenuOpen) {
                desktopPointerLayer = false;
            }
        }
        desktopPointerDepth = desktopPointerLayer.getChildDepthAtPoint(desktopPointerX, desktopPointerY);
        if (desktopPointerDepth) {
            desktopPointerId = desktopFrontOrder.substr((desktopPointerDepth - 1) * 8, 8);
            desktopPointerPane = desktopPointerLayer.getInstanceAtDepth(desktopPointerDepth);
            if (desktopPointerPane._desktopIdentity) {
                desktopPointerId = desktopPointerPane._desktopIdentity;
            }
            desktopPointerNumericId = ("0x" + desktopPointerId) * 1;
            desktopPointerGroup = desktopGroupIds.indexOf("|" + desktopPointerNumericId + "|") + 1;
            if (desktopPointerGroup + !(!desktopPointerPane._desktopCloseDepth)) {
                desktopPointerChild = desktopPointerPane.getChildDepthAtPoint(desktopPointerX, desktopPointerY);
                if (desktopPointerChild * (desktopPointerGroup + !(desktopPointerChild - desktopPointerPane._desktopCloseDepth))) {
                    var child = desktopPointerPane.getInstanceAtDepth(desktopPointerChild);
                    if (child._desktopIdentity) {
                        desktopPointerId = child._desktopIdentity;
                        desktopPointerPane = child;
                    }
                }
            }
        }
    }
}
