// Copyright (c) 2026 bhgv
// EN: Prepare the latest native extent independently of acknowledged hit geometry.
// RU: Подготовить последние размеры окна независимо от подтверждённой геометрии попаданий.


// EN: Copy bounded width and height in pixels. A new pair replaces any older unsent plan.
// RU: Скопировать допустимые ширину и высоту в пикселях. Новая пара заменяет старый план.
function prepareDesktopResize(width, height) {
    if (Math.abs(width - desktopResizeWidth) + Math.abs(height - desktopResizeHeight)) {
        desktopResizeWidth = width;
        desktopResizeHeight = height;
        var difference = Math.abs(width - desktopFrontWidth) + Math.abs(height - desktopFrontHeight);
        desktopResizePending = !(!difference);
        if (desktopFront) {
            var preview = _root.previewDesktopViewport(width, height);
            desktopPresentation = desktopPresentation + 1;
            var published = hostInput.publishFrame(desktopPresentation);
        }
        if (desktopResizePlan.task) {
            var cancelled = desktopResizePlan.task.cancel();
        }
        desktopResizePlan = _root.startDesktopGesture([width, height]);
    }
}
