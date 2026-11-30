// Copyright (c) 2026 bhgv
// EN: Paint one visible desktop item on its actual MovieClip owner.
// RU: Нарисовать видимый элемент в его настоящем родителе MovieClip.


// EN: Apply the wire style and publish geometry/text to the staged layer or group.
// RU: Применить стиль и добавить геометрию и текст в подготовленный слой или группу.
function composeDesktopItem() {
    desktopBand = false;
    desktopHeaderHeight = 24;
    desktopActiveStyles = "159d";
    desktopActiveItem = desktopActiveStyles.indexOf(desktopWire.substr(100, 1)) + 1;
    desktopActiveItem = !(!desktopActiveItem);
    desktopGroupSet = _root.registerDesktopGroup();
    if (desktopGroup) {
        desktopBand = true;
        desktopHeaderHeight = 28;
    }
    if (!(desktopId - 12)) {
        desktopRightLayer._x = desktopWidth - desktopW;
    }
    desktopPanes = ",1,2,3,4,5,6,7,8,";
    if (desktopPanes.indexOf("," + desktopId + ",") + 1) {
        desktopBand = true;
    }
    if (!(desktopId - 55) * !(!desktopWire.substr(125))) {
        desktopBand = true;
    }
    desktopTabs = ",30,31,32,33,34,35,36,37,";
    desktopTab = desktopTabs.indexOf("," + desktopId + ",") + 1;
    desktopPlaced = _root.placeDesktopItem();
    if (desktopOwner) {
        var depth = desktopSeen;
        if (!(Math.max(13, desktopParent) - desktopParent)) {
            // The close button has a fixed depth above the pane's own display and controls.
            // Кнопка закрытия занимает фиксированную глубину над содержимым и кнопками панели.
            depth = 32;
            desktopOwner._desktopCloseDepth = depth;
        }
        desktopPane = desktopOwner.createEmptyMovieClip("item" + desktopId, depth);
        desktopPane._desktopIdentity = desktopWire.substr(37, 8);
        desktopPane._x = desktopX;
        desktopPane._y = desktopY;
        if (desktopBand * !(desktopParent - 1) * (desktopGroup + (desktopPanes.indexOf("," + desktopId + ",") + 1))) {
            desktopPane._dragRasterKey = desktopId;
            desktopPane._dragRasterWidth = desktopW;
            desktopPane._dragRasterHeight = desktopH;
            desktopPane._dragRasterHeader = desktopHeaderHeight;
        }
        if (!desktopItemVisible) {
            desktopPane._visible = false;
        }
        desktopPaint = _root.paintDesktopTheme();
        if (TextField) {
            desktopTextDrawn = _root.drawDesktopText();
        }
        desktopSourceRegistered = _root.registerDesktopSource();
    }
}
