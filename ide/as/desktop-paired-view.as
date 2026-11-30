// Copyright (c) 2026 bhgv
// EN: Install the event-driven desktop after the owner loads the SWF.
// RU: Установить обработку событий desktop после загрузки SWF владельцем.
desktopFrontDepth = 10;
desktopSign = "89abcdef";
desktopPresentation = 0;
desktopDragGeneration = 0;
desktopResizeGeneration = 0;
ideDraw = [];
desktopOutgoing = "";
desktopVectorJobs = [];
desktopVectorCache = [];
desktopNotifications = styxTerminal.enableNotifications();
if (hostInput) {
    desktopInputEnabled = hostInput.enable();
    desktopResizeEnabled = hostInput.enableResize(240, 160, 2048, 2048);
}
