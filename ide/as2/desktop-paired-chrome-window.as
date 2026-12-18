// Copyright (c) 2026 bhgv

function setDesktopWindowMetadata() {
    if (desktopBand * (desktopGroup + (desktopPanes.indexOf("," + desktopId + ",") + 1))) {
        if (!(desktopParent - 1) + !(desktopParent - 4)) {
            desktopPane._desktopWindowRoot = desktopId;
            desktopPane._desktopTitleHeight = desktopHeaderHeight;
            var state = ("0x" + desktopWire.substr(93, 8)) * 1;
            var flags = Math.floor(state / 268435456);
            desktopPane._desktopMaximized = !!(!(desktopParent - 4) + flags - 2 * Math.floor(flags / 2));
            desktopPane._desktopSized = !!Math.floor(flags / 2);
        }
        if (desktopActiveItem * (desktopPanes.indexOf("," + desktopId + ",") + 1)) {
            desktopStagedActive = desktopId;
            if (desktopOwner._desktopWindowRoot) {
                desktopStagedActive = desktopOwner._desktopWindowRoot;
            }
        }
    }
}
