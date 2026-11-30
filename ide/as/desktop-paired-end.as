// Copyright (c) 2026 bhgv
// EN: Publish the matched scene, its hit map and its acknowledged dimensions.
// RU: Опубликовать согласованный снимок, карту попаданий и подтверждённые размеры.


// EN: Commit one EndView with matching ticket and descriptor count.
// RU: Принять EndView с совпадающими билетом и числом записей.
function endDesktopScene() {
    if (desktopOpen) {
        desktopRecordTicket = desktopWire.substr(29, 8);
        if (!desktopRecordTicket.indexOf(desktopTicket)) {
            desktopVectorExpected = ("0x" + desktopWire.substr(37, 8)) * 1;
            var valid = desktopExpected * !(desktopSeen - desktopExpected) * !desktopVectorFailed
                * !desktopVectorRemaining * !(desktopVectorJobs.length - desktopVectorExpected);
            if (valid) {
                if (desktopVectorCount - desktopVectorExpected + desktopMirrorIndex - desktopMirrorJobs.length) {
                    desktopSceneEnded = true;
                } else {
                    if (desktopFront) {
                        desktopFront._visible = false;
                    }
                    if (desktopResizeEnabled) {
                        if (!desktopFrontWidth + Math.abs(desktopWidth - desktopFrontWidth)
                            + Math.abs(desktopHeight - desktopFrontHeight)) {
                            var viewport = hostInput.commitViewport(desktopWidth, desktopHeight);
                        }
                    }
                    if (desktopDragTask) {
                        var cancelled = desktopDragTask.cancel();
                        desktopDragGeneration = desktopDragGeneration + 1;
                        desktopDragTask = false;
                        desktopDragResult = false;
                        desktopDragRelease = false;
                        desktopDragWaiting = false;
                    }
                    desktopFront = desktopPending;
                    desktopFrontDepth = desktopDepth;
                    desktopFront._visible = true;
                    desktopFrontOrder = desktopStagedOrder;
                    desktopFrontTicket = desktopTicket;
                    desktopFrontWidth = desktopWidth;
                    desktopFrontHeight = desktopHeight;
                    desktopFrontSources = desktopSources;
                    desktopFrontSourcePositions = desktopSourcePositions;
                    desktopFrontGroups = desktopStagedGroups;
                    desktopFrontGroupPositions = desktopGroupPositions;
                    desktopFrontTableX = desktopTableX;
                    desktopFrontTableY = desktopTableY;
                    desktopFrontTableScale = desktopScale;
                    desktopFrontVectorCameras = desktopStagedVectorCameras;
                    desktopFrontVectorSlots = desktopVectorSlots;
                    desktopFrontInkStyles = desktopStagedInkStyles;
                    if (desktopInkClip) {
                        desktopInkDiscarded = _root.discardDesktopInk();
                    }
                    desktopReady = !desktopInkSending;
                    if (desktopResizeWidth) {
                        var difference = Math.abs(desktopResizeWidth - desktopWidth)
                            + Math.abs(desktopResizeHeight - desktopHeight);
                        desktopResizePending = !(!difference);
                    }
                    if (desktopInputEnabled) {
                        desktopPresentation = desktopPresentation + 1;
                        desktopPresented = hostInput.publishFrame(desktopPresentation);
                    }
                    desktopVectorCache = desktopVectorNextCache;
                    desktopSceneEnded = false;
                }
            }
            if (!valid + !desktopSceneEnded) {
                desktopOpen = false;
                var reset = _root.resetDesktopVectorScene();
            }
        }
    }
}
