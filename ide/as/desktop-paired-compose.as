// Copyright (c) 2026 bhgv
// EN: Paint one visible desktop item on its actual MovieClip owner.
// RU: Нарисовать видимый элемент в его настоящем родителе MovieClip.


// EN: Apply the wire style to the supplied owner/depth, or resolve the staged
// layer and depth for a complete scene. buttonArt is an optional sibling
// whose drawing can be copied. Each child owns its own label and hit ID.
// RU: Применить стиль к заданным owner/depth либо выбрать слой и глубину
// полного снимка. buttonArt позволяет скопировать рисунок соседнего клипа.
// Подпись и ID попадания у каждой кнопки свои.
function composeDesktopItem(owner, depth, buttonArt) {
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
    if (owner) {
        desktopOwner = owner;
    } else {
        desktopPlaced = _root.placeDesktopItem();
        depth = desktopSeen;
    }
    if (desktopOwner) {
        if (!(Math.max(13, desktopParent) - desktopParent)) {
            // The close button has a fixed depth above the pane's own display and controls.
            // Кнопка закрытия занимает фиксированную глубину над содержимым и кнопками панели.
            depth = 32;
            desktopOwner._desktopCloseDepth = depth;
        }
        desktopPane = false;
        if (buttonArt) {
            desktopPane = buttonArt.duplicateMovieClip("item" + desktopId, depth);
        }
        var redrawDesktopItem = !desktopPane;
        if (redrawDesktopItem) {
            desktopPane = desktopOwner.createEmptyMovieClip("item" + desktopId, depth);
        }
        desktopPane._desktopIdentity = desktopWire.substr(37, 8);
        desktopPane._x = desktopX;
        desktopPane._y = desktopY;
        desktopPane._hitWidth = desktopW;
        desktopPane._hitHeight = desktopH;
        var window = _root.setDesktopWindowMetadata();
        if (desktopBand * (!(desktopParent - 1) + !(desktopParent - 4)) *
            (desktopGroup + (desktopPanes.indexOf("," + desktopId + ",") + 1))) {
            desktopPane._dragRasterKey = desktopId;
            desktopPane._dragRasterWidth = desktopW;
            desktopPane._dragRasterHeight = desktopH;
            desktopPane._dragRasterHeader = desktopHeaderHeight;
            if (!owner * desktopInputEnabled * !(desktopParent - 1)) {
                desktopStagedPaneWorkers[desktopId] = true;
                var worker = desktopPaneWorkers[desktopId];
                if (!worker.task) {
                    worker = _root.createDesktopPaneWorker();
                    desktopPaneWorkers[desktopId] = worker;
                }
                worker.retire = false;
            }
        }
        if (!desktopItemVisible) {
            desktopPane._visible = false;
        }
        if (redrawDesktopItem) {
            if (!owner) {
                desktopPaint = _root.paintDesktopArt();
            } else {
                desktopPaint = _root.paintDesktopTheme();
            }
        } else {
            desktopLightLabel = !(!desktopWire.substr(100, 1).indexOf("3"));
        }
        if (TextField) {
            desktopTextDrawn = _root.drawDesktopText();
        }
        desktopSourceRegistered = _root.registerDesktopSource();
    }
}
