// Copyright (c) 2026 bhgv

function setDesktopWindowMetadata() {
    if (desktopBand * (desktopGroup + (desktopPanes.indexOf("," + desktopId + ",") + 1))) {
        if (!(desktopParent - 1) + !(desktopParent - 4)) {
            desktopPane._desktopWindowRoot = desktopId;
            desktopPane._desktopTitleHeight = desktopHeaderHeight;
            desktopPane._desktopMaximized = !(desktopParent - 4);
        }
        if (desktopActiveItem * (desktopPanes.indexOf("," + desktopId + ",") + 1)) {
            desktopStagedActive = desktopId;
            if (desktopOwner._desktopWindowRoot) {
                desktopStagedActive = desktopOwner._desktopWindowRoot;
            }
        }
    }
}
